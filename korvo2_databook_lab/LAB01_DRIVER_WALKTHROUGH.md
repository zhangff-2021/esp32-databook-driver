# Lab 01：UART 寄存器级驱动是怎么写出来的

这一篇不是讲“怎么运行 Lab 01”，而是讲：**看到一块 UART 外设时，怎样从 Databook / TRM 推导出驱动代码。**

本实验里的 UART 驱动文件是：

```text
main/mmio.h
main/uart_reg_lab.c
main/uart_reg_lab.h
```

先明确一个边界：当前 ESP32-S3 启动后，ROM/IDF 已经把 console UART 初始化到了 115200 8N1。Lab 01 目前实验的是：

1. 如何直接读 UART 寄存器；
2. 如何直接往 UART FIFO 写字节；
3. 如何从 UART FIFO 轮询读字节；
4. 如何关闭 UART 中断，避免和 monitor 冲突。

这已经是一个真实的最小寄存器驱动。完整的“从复位重新配置 clocks / GPIO / baudrate”版本，可以作为 Lab 01B 再补，因为那样会临时改变当前 monitor 所依赖的 UART 配置。

## 1. 驱动不是函数，而是一张硬件映射表

写寄存器驱动前，不要先写 C 函数。先建一张表：

| 项目 | 在 ESP32-S3 中的答案 |
|---|---|
| UART0 基地址 | `DR_REG_UART_BASE` |
| FIFO 数据寄存器 | `UART0_BASE + 0x00` |
| 中断原始状态 | `UART0_BASE + 0x04` |
| 中断使能 | `UART0_BASE + 0x0c` |
| 中断清除 | `UART0_BASE + 0x10` |
| 状态寄存器 | `UART0_BASE + 0x1c` |
| 配置寄存器 0 | `UART0_BASE + 0x20` |
| 时钟配置寄存器 | `UART0_BASE + 0x78` |
| TX/RX 数据入口 | `UART_FIFO_REG` |
| RX FIFO 计数 | `UART_STATUS_REG[9:0]` |
| TX FIFO 计数 | `UART_STATUS_REG[25:16]` |
| RX FIFO 复位 | `UART_CONF0_REG[17]` |

这张表来自 TRM 或 SoC 头文件，不要猜。

当前代码把这些偏移写成：

```c
#define UART0_BASE          (DR_REG_UART_BASE)
#define UART_FIFO_REG0      (UART0_BASE + 0x00)
#define UART_STATUS_REG0    (UART0_BASE + 0x1c)
#define UART_CONF0_REG0     (UART0_BASE + 0x20)
#define UART_CLK_CONF_REG0  (UART0_BASE + 0x78)
```

这就是驱动的第一层：把芯片手册中的“地址”变成代码中的“符号”。

## 2. 为什么必须有 `volatile`

`mmio.h` 中只有一个真正核心的宏：

```c
#define MMIO32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))
```

它做了三件事：

1. `(uintptr_t)(addr)`：把地址当整数处理；
2. `(volatile uint32_t *)`：告诉编译器这是硬件寄存器；
3. `*`：解引用，产生真正的 load/store。

如果没有 `volatile`，编译器可能认为：

```c
MMIO_WRITE(A, 1);
MMIO_WRITE(A, 1);
```

两次写一样，第二次可以删掉。但对硬件来说，第二次写可能是启动传输、清中断或复位 FIFO，绝对不能删。

所以寄存器驱动里所有 MMIO 指针都必须加 `volatile`。

## 3. 位域不是魔法数字：从 TRM 抄到代码

UART 状态寄存器里有两个关键位域：

```text
UART_STATUS_REG
  [9:0]   RXFIFO_CNT   当前 RX FIFO 中有多少字节
  [25:16] TXFIFO_CNT   当前 TX FIFO 中有多少字节
  [15]    RXD           RX 引脚电平
  [31]    TXD           TX 引脚电平
```

代码里写成：

```c
static uint32_t uart0_tx_fifo_count(void)
{
    return MMIO_GET_BITS(MMIO_READ(UART_STATUS_REG0), 16, 25);
}

static uint32_t uart0_rx_fifo_count(void)
{
    return MMIO_GET_BITS(MMIO_READ(UART_STATUS_REG0), 0, 9);
}
```

这就是“位域 → 驱动函数”的转换。

注意这里不是读一个叫 `RXFIFO_CNT` 的寄存器，而是读 `STATUS` 寄存器，再从里面裁出 bit 0~9。很多新手卡在这里，是因为把寄存器和位域混成了一回事。

## 4. 怎么从 TRM 推导出发送函数

UART 发送的最小硬件流程是：

```text
读 STATUS.TXFIFO_CNT
    ↓
判断 FIFO 是否还有空间
    ↓
有空间则写一个字节到 UART_FIFO_REG
    ↓
UART 硬件自动把 FIFO 数据串行化到 TXD 引脚
```

对应代码：

```c
static void uart0_wait_tx_space(void)
{
    for (uint32_t retry = 0; retry < 100000U; retry++) {
        if (uart0_tx_fifo_count() < 126U) {
            return;
        }
    }
}

static void uart0_putc_reg(uint8_t ch)
{
    uart0_wait_tx_space();
    MMIO_WRITE(UART_FIFO_REG0, ch);
}
```

逐步解释：

- `uart0_tx_fifo_count()` 读的是硬件真实状态；
- `126U` 是给 128 字节 FIFO 留的安全余量；
- `MMIO_WRITE(UART_FIFO_REG0, ch)` 是真正把数据塞进 TX FIFO；
- 后面的并串转换、起始位、停止位、波特率，都由 UART 硬件完成。

驱动工程师要做的是：在正确时刻读写正确寄存器，而不是用软件模拟 TX 波形。

## 5. 怎么从 TRM 推导出接收函数

UART 接收的最小硬件流程是：

```text
读 STATUS.RXFIFO_CNT
    ↓
如果大于 0，说明 FIFO 里有数据
    ↓
读一次 UART_FIFO_REG
    ↓
硬件弹出一个收到的字节
```

对应代码：

```c
uint32_t uart_reg_lab_poll_rx(uint8_t *buffer, uint32_t max_count)
{
    uint32_t count = 0;

    while ((count < max_count) && (uart0_rx_fifo_count() > 0U)) {
        buffer[count] = (uint8_t)MMIO_READ(UART_FIFO_REG0);
        count++;
    }

    return count;
}
```

这里的关键是：`UART_FIFO_REG` 对写来说送进 TX FIFO，对读来说弹出 RX FIFO。一个地址，两个方向，这是硬件设计中非常常见的模式。

## 6. 为什么实验开始要清 RX FIFO

monitor 在启动阶段可能已经收到了一些字节，或者你自己的输入可能残留在 RX FIFO 中。Lab 01 为了让 `[RX] byte=0x36` 这类验证结果干净，会先清 RX FIFO：

```c
static void uart0_flush_rx_fifo(void)
{
    MMIO_SET(UART_CONF0_REG0, MMIO_BIT(17));
    MMIO_CLR(UART_CONF0_REG0, MMIO_BIT(17));

    while (uart0_rx_fifo_count() > 0U) {
        (void)MMIO_READ(UART_FIFO_REG0);
    }
}
```

这里对应 TRM 的：

```text
UART_CONF0_REG[17] = UART_RXFIFO_RST
```

这是一个典型的“自清零复位位”用法：

1. 写 1：复位 RX FIFO；
2. 写 0：释放复位；
3. 再循环读空可能残留的数据。

如果你跳过第 2 步，FIFO 会一直处于复位状态。

## 7. 为什么要关中断

Lab 01 使用轮询方式读 RX FIFO。如果 UART 中断仍然打开，IDF 的中断处理和你的轮询可能同时访问同一个 UART 状态，导致实验现象不干净。

所以代码直接写：

```c
MMIO_WRITE(UART_INT_ENA_REG0, 0U);
MMIO_WRITE(UART_INT_CLR_REG0, 0xFFFFFU);
```

这里要理解两类寄存器：

- `INT_ENA`：哪些中断允许送到 CPU；
- `INT_CLR`：写 1 清除对应中断标志。

`INT_CLR` 通常是 W1C（write-1-to-clear），不是普通 RW。W1C 寄存器不能靠“读-改-写”理解，写 1 是动作，不是状态。

## 8. 真正的 UART 驱动分层

一个可复用 UART 驱动通常分这几层：

```text
寄存器定义层
  UART0_BASE、寄存器偏移、位域 mask

原子访问层
  MMIO_READ / MMIO_WRITE / MMIO_SET / MMIO_CLR

外设配置层
  clock enable、reset、GPIO matrix、baudrate、data bits、FIFO threshold

数据路径层
  uart_putc / uart_getc / uart_write / uart_read

状态与错误层
  RX overflow、frame error、parity error、timeout

中断层
  ISR、INT_ST、INT_CLR、Ringbuffer

DMA 层
  GDMA channel、descriptor、inlink/outlink
```

当前 Lab 01 只实现了：

- 寄存器定义层；
- 原子访问层；
- 部分数据路径层；
- 最小状态检查层；
- 关中断的冲突规避。

所以它是**教学型最小驱动**，不是产品级 UART 驱动。

## 9. 如果要写完整 UART 初始化，下一步查什么

完整初始化要继续从 TRM 查这些寄存器：

```text
SYSTEM_PERIP_CLK_EN0_REG    UART0 时钟使能
SYSTEM_PERIP_RST_EN0_REG    UART0 复位
IO_MUX_GPIO43_REG           U0TXD 管脚功能
IO_MUX_GPIO44_REG           U0RXD 管脚功能
GPIO_FUNC12_OUT_SEL_CFG_REG U0TXD 信号索引 12
GPIO_FUNC12_IN_SEL_CFG_REG  U0RXD 信号索引 12
UART_CLK_CONF_REG           UART 时钟源选择
UART_CLKDIV_REG             波特率整数/小数分频
UART_CONF0_REG              数据位、停止位、校验、FIFO 复位
```

相关的硬件事实：

```text
U0TXD_OUT_IDX = 12
U0RXD_IN_IDX  = 12
U0TXD_GPIO_NUM = 43
U0RXD_GPIO_NUM = 44
```

这些值来自 ESP32-S3 SoC 头文件，本质上是把 TRM 的 GPIO Matrix 表格翻译成了宏。

## 10. 你真正要掌握的思维

写寄存器驱动时，脑子里Always按照这个顺序走：

```text
我要控制什么硬件行为？
    ↓
这个行为由哪个寄存器哪个 bit 控制？
    ↓
这个寄存器是 RW / RO / WO / W1C 吗？
    ↓
写之前要不要先使能 clock / 释放 reset？
    ↓
写完之后需要 conf_upgate 或短暂延时吗？
    ↓
读回状态寄存器验证硬件是否真的执行了
```

Lab 01 的代码虽然短，但已经包含这条链路。你现在要做的不是背它，而是能指出每一行代码对应的硬件含义。
