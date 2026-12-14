# Lab 02：I2C 寄存器级驱动是怎么写出来的

这一篇讲清楚 Lab 02 不是“怎么扫描地址”，而是：**怎样根据 I2C 协议和 ESP32-S3 I2C 控制器手册，从零写出一个最小 I2C master 驱动。**

对应代码：

```text
main/i2c_reg_scan.c
main/i2c_reg_scan.h
```

目标不是调用 `driver/i2c_master.h`，而是直接用 MMIO 完成：

```text
时钟 / 复位 → GPIO Matrix → I2C master 模式 → 命令序列 → 等待状态 → 判断 ACK
```

## 1. 先写寄存器表，不要先写代码

从 ESP32-S3 TRM 或 SoC 头文件查到 I2C0 的关键寄存器：

| 寄存器 | 偏移 | 作用 |
|---|---:|---|
| `I2C_SCL_LOW_PERIOD_REG` | `0x00` | SCL 低电平周期 |
| `I2C_CTR_REG` | `0x04` | master/slave、START、FSM reset、conf upgate |
| `I2C_SR_REG` | `0x08` | ACK、BUSY、FIFO 计数等状态 |
| `I2C_TO_REG` | `0x0c` | 超时配置 |
| `I2C_FIFO_CONF_REG` | `0x18` | FIFO 复位、FIFO pointer 使能 |
| `I2C_DATA_REG` | `0x1c` | TX/RX FIFO 数据口 |
| `I2C_INT_RAW_REG` | `0x20` | 原始中断/状态标志 |
| `I2C_INT_CLR_REG` | `0x24` | 清标志 |
| `I2C_SDA_HOLD_REG` | `0x30` | SDA hold 时间 |
| `I2C_SDA_SAMPLE_REG` | `0x34` | SDA 采样点 |
| `I2C_SCL_HIGH_PERIOD_REG` | `0x38` | SCL 高电平周期 |
| `I2C_SCL_START_HOLD_REG` | `0x40` | START 保持时间 |
| `I2C_SCL_RSTART_SETUP_REG` | `0x44` | Repeated START 建立时间 |
| `I2C_SCL_STOP_HOLD_REG` | `0x48` | STOP 保持时间 |
| `I2C_SCL_STOP_SETUP_REG` | `0x4c` | STOP 建立时间 |
| `I2C_CLK_CONF_REG` | `0x54` | 时钟分频 |
| `I2C_COMD0~3_REG` | `0x58~0x64` | 命令序列 |
| `I2C_SCL_ST_TIME_OUT_REG` | `0x78` | SCL 卡低超时 |
| `I2C_SCL_MAIN_ST_TIME_OUT_REG` | `0x7c` | 主状态机超时 |

代码第一步就是把这些表格变成宏：

```c
#define I2C0_BASE (DR_REG_I2C_EXT_BASE)
#define I2C_CTR_REG0 (I2C0_BASE + 0x04)
#define I2C_SR_REG0  (I2C0_BASE + 0x08)
#define I2C_DATA_REG0 (I2C0_BASE + 0x1c)
#define I2C_INT_RAW_REG0 (I2C0_BASE + 0x20)
```

这一步的意义是：**以后每条 C 语句都能直接映射到手册上的一个寄存器。**

## 2. I2C 控制器不是“写地址就完事”

I2C 外设内部有几个独立模块：

```text
SYSTEM clock/reset
    ↓
I2C clock divider
    ↓
FSM 状态机
    ↓
Command registers COMD0~COMDn
    ↓
TX FIFO / RX FIFO
    ↓
GPIO Matrix / IO MUX
    ↓
物理 SCL/SDA
```

所以一个最小驱动必须按依赖顺序初始化：

```text
1. 打开 I2C0 时钟
2. 释放 I2C0 复位
3. 配置 GPIO17 / GPIO18 复用
4. 设置 I2C 时钟和时序寄存器
5. 设置 master mode
6. 复位 FSM 和 FIFO
7. 才能发 START
```

少了任何一步，都可能表现为“扫描不到设备”。

## 3. 时钟和复位：先有电，才有寄存器

代码：

```c
MMIO_SET(SYSTEM_PERIP_CLK_EN0_REG0, I2C_EXT0_CLK_EN);
MMIO_SET(SYSTEM_PERIP_RST_EN0_REG0, I2C_EXT0_CLK_EN);
MMIO_CLR(SYSTEM_PERIP_RST_EN0_REG0, I2C_EXT0_CLK_EN);
```

对应硬件动作：

```text
PERIP_CLK_EN0[7] = 1   打开 I2C_EXT0 时钟
PERIP_RST_EN0[7] = 1   拉住 I2C_EXT0 复位
PERIP_RST_EN0[7] = 0   释放 I2C_EXT0 复位
```

这是很多 SoC 外设的通用套路。不要假设外设上电就能用。尤其是像 I2C 这种挂在系统总线上的外设，clock gate 没打开时，你写寄存器的动作可能根本没有意义。

## 4. GPIO Matrix：ESP32-S3 的引脚不是固定映射

板上信号：

```text
SCL = GPIO18
SDA = GPIO17
```

ESP32-S3 的 I2C 信号索引来自 SoC 头文件：

```text
I2CEXT0_SCL_IN_IDX  = 89
I2CEXT0_SCL_OUT_IDX = 89
I2CEXT0_SDA_IN_IDX  = 90
I2CEXT0_SDA_OUT_IDX = 90
```

注意：I2C 的输入和输出索引是分开的，但 SCL in/out 都用 89，SDA in/out 都用 90。

代码做了四类配置：

### 4.1 打开 GPIO 输入

```c
MMIO_WRITE(GPIO_PIN17_REG0, MMIO_READ(GPIO_PIN17_REG0) | MMIO_BIT(2));
MMIO_WRITE(GPIO_PIN18_REG0, MMIO_READ(GPIO_PIN18_REG0) | MMIO_BIT(2));
```

I2C 是开漏双向总线，master 必须能读到 SDA/SCL 的实际电平，所以输入 path 必须打开。

### 4.2 输出使能

```c
MMIO_SET(GPIO_ENABLE_W1TS_REG0, MMIO_BIT(17) | MMIO_BIT(18));
```

`W1TS` 表示 write-1-to-set，写 1 把对应 GPIO 输出使能置位。

### 4.3 IO_MUX 选择 GPIO 功能

```c
MMIO_WRITE(IO_MUX_GPIO17_REG,
           (MMIO_READ(IO_MUX_GPIO17_REG) & ~(0x7U << 12)) | (1U << 12));
```

这里把 GPIO17/18 的 IO_MUX 功能选择为 GPIO 矩阵路径，而不是固定外设功能。

### 4.4 输出矩阵和输入矩阵

```c
MMIO_WRITE(GPIO_FUNC17_OUT_SEL_CFG_REG0, ... | 90U);  // SDA_OUT
MMIO_WRITE(GPIO_FUNC18_OUT_SEL_CFG_REG0, ... | 89U);  // SCL_OUT

MMIO_WRITE(GPIO_FUNC89_IN_SEL_CFG_REG0, 18U | MMIO_BIT(7));
MMIO_WRITE(GPIO_FUNC90_IN_SEL_CFG_REG0, 17U | MMIO_BIT(7));
```

这里最容易错：

- `GPIO_FUNC17_OUT_SEL` 配的是这个 GPIO 输出什么信号；
- `GPIO_FUNC89_IN_SEL` 配的是 I2C SCL 信号从哪个 GPIO 读进来；
- `MMIO_BIT(7)` 是 `SIG_IN_SEL`，表示走 GPIO Matrix 输入。

之前扫描失败，一个根因就是把输入矩阵配置写反/写错。驱动调试时，这类错误不会给你编译错误，只会让你看到总线超时。

## 5. master 模式：CTR 寄存器的关键位

代码定义：

```c
#define I2C_CTR_SDA_FORCE_OUT   MMIO_BIT(0)
#define I2C_CTR_SCL_FORCE_OUT   MMIO_BIT(1)
#define I2C_CTR_MS_MODE         MMIO_BIT(4)
#define I2C_CTR_TRANS_START     MMIO_BIT(5)
#define I2C_CTR_FSM_RST         MMIO_BIT(10)
#define I2C_CTR_CONF_UPGATE     MMIO_BIT(11)

#define I2C_CTR_BASE_VALUE \
    (I2C_CTR_SDA_FORCE_OUT | I2C_CTR_SCL_FORCE_OUT | I2C_CTR_MS_MODE)
```

其中：

- `bit0/bit1`：让 SDA/SCL 输出由 I2C 控制器驱动；
- `bit4 MS_MODE`：master 模式；
- `bit5 TRANS_START`：启动命令序列；
- `bit10 FSM_RST`：复位 I2C 状态机；
- `bit11 CONF_UPGATE`：把配置同步到硬件。

所以 `CTR = 0x13` 的含义是：

```text
bit0 = 1  SDA force out
bit1 = 1  SCL force out
bit4 = 1  master mode
```

这说明你的 I2C 控制器确实处于 master 模式。

## 6. 时序寄存器：为什么要写这些 period

代码里写了：

```c
MMIO_WRITE(I2C_SCL_LOW_PERIOD_REG0, 127U);
MMIO_WRITE(I2C_SCL_HIGH_PERIOD_REG0, 114U | (14U << 9));
MMIO_WRITE(I2C_SDA_HOLD_REG0, 63U);
MMIO_WRITE(I2C_SDA_SAMPLE_REG0, 127U);
MMIO_WRITE(I2C_SCL_START_HOLD_REG0, 127U);
MMIO_WRITE(I2C_SCL_RSTART_SETUP_REG0, 127U);
MMIO_WRITE(I2C_SCL_STOP_HOLD_REG0, 127U);
MMIO_WRITE(I2C_SCL_STOP_SETUP_REG0, 127U);
```

这些不是随便填的数字，而是对应 I2C 规范里的：

```text
tLOW     SCL 低电平时间
tHIGH    SCL 高电平时间
tHD DAT  SDA 变化后保持时间
tSU DAT  SDA 建立时间
tHD STA  START 后保持时间
tSU STA  repeated START 前建立时间
tSU STO  STOP 前建立时间
tHD STO  STOP 后总线空闲时间
```

当前配置并没有严格按示波器校准成 100 kHz，但它已经慢到足够让板上设备可靠 ACK。Lab 02 的第一目标是验证协议和控制链路；后面 Lab 06 会用示波器校准真实频率。

## 7. FIFO 复位为什么不在 CTR 里

早期代码把 FIFO reset 写到了 CTR 的 bit12/bit13，这是错的。

ESP32-S3 的 FIFO reset 在：

```text
I2C_FIFO_CONF_REG[12] = RX_FIFO_RST
I2C_FIFO_CONF_REG[13] = TX_FIFO_RST
I2C_FIFO_CONF_REG[14] = FIFO_PRT_EN
```

所以正确代码是：

```c
MMIO_WRITE(I2C_FIFO_CONF_REG0,
           (MMIO_READ(I2C_FIFO_CONF_REG0) |
            I2C_FIFO_RX_FIFO_RST | I2C_FIFO_TX_FIFO_RST) |
           I2C_FIFO_PRT_EN);
MMIO_WRITE(I2C_FIFO_CONF_REG0,
           (MMIO_READ(I2C_FIFO_CONF_REG0) &
            ~(I2C_FIFO_RX_FIFO_RST | I2C_FIFO_TX_FIFO_RST)) |
           I2C_FIFO_PRT_EN);
```

这就是典型的“寄存器查错”：不是逻辑错，而是写错寄存器。

## 8. 命令寄存器：I2C 驱动的微指令

ESP32-S3 I2C 控制器不是让你直接写 SDA/SCL，而是让你写命令序列。

`COMDx` 的核心编码是：

```text
[7:0]    byte_num
[10:8]   flags: ACK check / ACK expected / ACK value
[18:11]  opcode
```

代码把编码封装成函数：

```c
static uint32_t i2c_cmd(uint32_t opcode, uint32_t byte_num, uint32_t flags)
{
    return (byte_num & 0xFFU) |
           (flags & (0x7U << 8)) |
           ((opcode & I2C_CMD_OP_CODE_MASK) << I2C_CMD_OP_CODE_SHIFT);
}
```

这个函数是驱动里很重要的一层：**把手册中的位域拼装规则变成接口。**

常用 opcode：

```c
#define I2C_CMD_RESTART 6U
#define I2C_CMD_WRITE   1U
#define I2C_CMD_READ    3U
#define I2C_CMD_STOP    2U
#define I2C_CMD_END     4U
```

## 9. 地址扫描的一次完整事务

扫描一个 7-bit 地址时，我们要让硬件发出：

```text
START
发送地址字节 (addr7 << 1)
检查 ACK
STOP
END
```

对应代码：

```c
MMIO_WRITE(I2C_DATA_REG0, addr_write);

MMIO_WRITE(I2C_COMD0_REG0, i2c_cmd(I2C_CMD_RESTART, 0, 0));
MMIO_WRITE(I2C_COMD1_REG0, i2c_cmd(I2C_CMD_WRITE, 1, I2C_CMD_ACK_CHECK_EN));
MMIO_WRITE(I2C_COMD2_REG0, i2c_cmd(I2C_CMD_STOP, 0, 0));
MMIO_WRITE(I2C_COMD3_REG0, i2c_cmd(I2C_CMD_END, 0, 0));

MMIO_SET(I2C_CTR_REG0, I2C_CTR_TRANS_START);
MMIO_CLR(I2C_CTR_REG0, I2C_CTR_TRANS_START);
```

重点解释：

1. `addr_write = addr7 << 1`，最低位为 0，表示写；
2. `RESTART` 在空闲总线上等价于 START；
3. `WRITE 1 byte` 从 TX FIFO 取一个字节发出去；
4. `ACK_CHECK_EN` 让硬件在第 9 个 clock 检查从机 ACK；
5. `STOP` 结束事务；
6. `END` 告诉控制器命令序列结束；
7. 置位 `TRANS_START` 是真正启动。

`END` 很关键。没有 `END` 时，控制器可能继续按状态机理解后续命令，事务完成标志不稳定。

## 10. 状态判断：不要只看 TX FIFO watermark

早期日志里出现过：

```text
INT_RAW = 0x00000202
```

里面有 bit1 `TXFIFO_WM`，但这不代表设备 ACK 成功。TX FIFO watermark 只说明 FIFO 水位状态，和 I2C 总线协议完成不是一回事。

扫描时真正要判断的是：

```c
#define I2C_INT_NACK_RAW            MMIO_BIT(10)
#define I2C_INT_TRANS_COMPLETE_RAW  MMIO_BIT(7)
#define I2C_SCL_ST_TO_RAW           MMIO_BIT(13)
#define I2C_SCL_MAIN_ST_TO_RAW      MMIO_BIT(14)
```

判断逻辑：

```c
if (int_raw & I2C_INT_NACK_RAW) {
    return 0;              // 没有设备 ACK
}

if (int_raw & (I2C_SCL_ST_TO_RAW | I2C_SCL_MAIN_ST_TO_RAW)) {
    return 0;              // 总线卡住或状态机超时
}

if (int_raw & I2C_INT_TRANS_COMPLETE_RAW) {
    return 1;              // 事务完成且没有 NACK
}
```

这就是寄存器驱动里最常见的“状态机等待”：

```text
启动硬件 → 轮询状态位 → 分类处理结果 → 清标志
```

## 11. 7-bit 地址和 8-bit 地址字节

扫描结果：

```text
FOUND 7-bit address 0x18 (write 0x30, read 0x31)
```

I2C 设备本身使用 7-bit 地址 `0x18`。

在线上发送地址帧时，会发送 8 bit：

```text
0x18 << 1       = 0x30   写
(0x18 << 1)|1   = 0x31   读
```

所以 `0x30/0x31` 不是两个器件，而是同一个器件的读写方向。

Lab 03 读 ES8311 寄存器时必须用这个规则：

```text
7-bit addr = 0x18
write byte = 0x30
read byte  = 0x31
```

## 12. Lab 02 现在处于什么层次

当前 Lab 02 实现了：

- clock/reset；
- GPIO Matrix；
- I2C master；
- 命令编码；
- 写地址帧；
- ACK/NACK 判断；
- 超时判断；
- 地址扫描。

还没有实现：

- 读数据命令；
- repeated START；
- 寄存器地址写入；
- RX FIFO 读取；
- 中断方式；
- 严格示波器时序校准。

所以 Lab 02 是一个完整的“探测型 I2C master 驱动”，但不是完整的“寄存器读写 I2C 驱动”。Lab 03 才会补齐 `write_reg()` / `read_reg()`。

## 13. 下一步 Lab 03 怎么写

读 ES8311 的寄存器不是简单发送读地址，而是典型的两阶段事务：

```text
START
发送 0x30           // 写方向
发送寄存器地址       // 例如 0xFD
RESTART
发送 0x31           // 读方向
READ 1 byte
STOP
END
```

因此需要把 Lab 02 里的命令序列抽象成两个函数：

```c
int i2c_reg_write8(uint8_t addr7, uint8_t reg, uint8_t value);
int i2c_reg_read8(uint8_t addr7, uint8_t reg, uint8_t *value);
```

这就是从“扫描驱动”进化为“通用 I2C 寄存器访问驱动”。

## 14. 你要掌握的思维

I2C 驱动的核心不是 `0x30` 或 `0x31`，而是：

```text
协议事务 → 控制器命令 → FIFO 数据 → 状态位 → 错误处理
```

每一次写寄存器前，都问自己：

1. 这个动作在 I2C 总线上对应什么波形？
2. 这个波形由哪条 COMD 命令产生？
3. 数据放在哪个 FIFO？
4. 如何判断成功？是 ACK、TRANS_COMPLETE，还是读 FIFO 计数？
5. 失败时是 NACK、timeout、arbitration lost，还是 GPIO Matrix 错？

能回答这五个问题，才算真正会写 I2C 驱动。
