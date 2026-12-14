# databook_uart：寄存器级 UART 驱动 SDK

当前 `uart_reg_lab.c` 已经不再是驱动本身。它是一个很薄的验证程序，真正驱动代码在独立 ESP-IDF component：

```text
components/databook_uart/
├── CMakeLists.txt
├── databook_uart.c
└── include/databook_uart.h
```

这和 ESP-IDF 的组织方式一致：

```text
components/
  driver/
  esp_driver_uart/
  esp_hal_uart/
  soc/

main/
  app_main()
```

区别是这里不使用 IDF 的 UART driver / HAL API，而是自己按 TRM 寄存器实现一套最小 SDK。

## 1. SDK 对外接口

头文件：

```text
components/databook_uart/include/databook_uart.h
```

核心数据类型：

```c
typedef struct {
    uintptr_t base;
    uint32_t source_clk_hz;
    bool initialized;
} databook_uart_dev_t;
```

设备结构体保存驱动运行所需状态。真正的寄存器实现不暴露给用户。

配置结构体：

```c
typedef struct {
    uint32_t baud_rate;
    databook_uart_sclk_t sclk;
    uint32_t source_clk_hz;
    databook_uart_data_bits_t data_bits;
    databook_uart_stop_bits_t stop_bits;
    databook_uart_parity_t parity;
    databook_uart_pin_mode_t pin_mode;
    int tx_gpio;
    int rx_gpio;
    int tx_signal;
    int rx_signal;
} databook_uart_config_t;
```

这就是 SDK 的函数接口边界。应用层不应再直接写 `UART_CONF0_REG`。

## 2. 初始化流程

`databook_uart_init()` 当前按以下顺序配置UART：

```text
1. 根据 uart_num 选择 UART base / clock mask / reset mask
2. 打开 SYSTEM_PERIP_CLK_EN0 对应 clock gate
3. 写 SYSTEM_PERIP_RST_EN0，拉起复位再释放
4. 设置 GPIO 输入使能和输出使能
5. 配置 UART0 默认管脚或 GPIO Matrix 信号
6. 关闭所有 UART 中断并清中断
7. 选择 UART clock source
8. 根据 source_clk_hz 和 baud_rate 计算 CLKDIV / CLKDIV_FRAG / SCLK_DIV_NUM
9. 配置数据位、停止位、校验、FIFO 复位
10. 标记设备 initialized
```

这一整套流程就是“驱动 SDK”和“实验 demo”的区别。

## 3. 波特率计算

代码中的公式来自 ESP32-S3 UART 时钟分频结构：

```text
sclk_div = ceil(source_clk_hz / (4095 * baud_rate))
clk_div  = (source_clk_hz << 4) / (baud_rate * sclk_div)

UART_CLKDIV[11:0]      = clk_div >> 4
UART_CLKDIV_FRAG[23:20] = clk_div & 0xF
UART_CLK_CONF[19:12]   = sclk_div - 1
```

读回函数：

```c
uint32_t databook_uart_get_baudrate(const databook_uart_dev_t *dev);
```

_dump 时会打印读回波特率，你可以用它验证寄存器配置是否符合预期。

## 4. 验收入口

`main/uart_reg_lab.c` 现在只是 SDK 的调用示例：

```c
databook_uart_default_config(&config);
databook_uart_init(&s_uart0, 0, &config);

databook_uart_dump(&s_uart0);
databook_uart_disable_interrupts(&s_uart0);
databook_uart_flush_rx_fifo(&s_uart0);
databook_uart_write_string(&s_uart0, "...\r\n");
```

轮询 RX 时也只调用 SDK：

```c
return databook_uart_read(&s_uart0, buffer, max_count);
```

这说明驱动已经和应用层分离。

## 5. 当前边界

这个 SDK 是**真实驱动雏形**，但还没有做到产品级完整：

已实现：

- clock/reset；
- UART0 默认管脚和 GPIO Matrix 基本配置；
- clock source 和波特率计算；
- 8N1 等常见格式配置；
- FIFO 复位；
- 中断关闭；
- 轮询 TX/RX；
- 寄存器 dump；
- 读回波特率。

未实现：

- UART1/UART2 完整 GPIO Matrix 验证；
- 中断 RX/TX；
- ringbuffer；
- DMA；
- 错误统计和流控；
- 低功耗管理；
- 多线程锁。

所以正确说法是：

```text
这是一个寄存器级、可复用、组件化的 UART 驱动 SDK 雏形，
不是最终产品级 UART 驱动。
```

## 6. 编译与验证

在 ESP-IDF Terminal 中执行：

```powershell
cd D:\work\esp\korvo2_databook_lab
idf.py -p COM3 flash monitor
```

期望看到：

```text
UART register dump from databook_uart SDK
Baudrate   = 115200
[Lab 01] databook_uart SDK demo
[UART_SDK] setup done
```

输入 `6abc` 后，应该看到：

```text
[RX] byte=0x36
[RX] byte=0x61
[RX] byte=0x62
[RX] byte=0x63
```

如果初始化配置让 console 失去输出，不要慌，先把 `DATABOOK_UART_PIN_MODE_UART0_DEFAULT` 保持默认，不要切到 GPIO Matrix 模式。
