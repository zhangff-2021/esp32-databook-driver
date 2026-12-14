# 硬件 Databook 学习路线（非 SDK 依赖版）

## 核心原则

基于硬件 databook 的开发，不依赖 ESP-IDF、STM32 HAL、Linux driver API 中的某一个具体版本。

真正的主线是：

```text
Hardware Databook / TRM / Datasheet
        ↓
寄存器地址、位域、复位值、访问属性
        ↓
时钟、复位、引脚复用、中断、DMA
        ↓
C 语言 volatile / 位操作 / 内存映射
        ↓
逻辑分析仪、示波器、JTAG、寄存器 dump 验证
```

SDK 和现有驱动只作为参考答案，不能作为学习主线。

## SDK 的定位

可以不用 IDF 6.1，也不需要使用：

- `driver/uart.h`
- `driver/i2c_master.h`
- `driver/spi_master.h`
- `driver/sdmmc_host.h`
- ESP-ADF codec API

但可以用它们做交叉验证：

- 看官方代码最终写了哪些寄存器
- 看时钟源、分频、GPIO 矩阵如何配置
- 看中断和 DMA 描述符怎样组织
- 看外部芯片初始化顺序

学习目标是：看完 databook 后，自己能写出寄存器访问代码，而不是只会调 API。

## 通用寄存器访问框架

所有外设本质上都是内存映射寄存器。先掌握这套模板：

```c
#define MMIO32(addr)        (*(volatile uint32_t *)(addr))

#define REG_READ(reg)       MMIO32(reg)
#define REG_WRITE(reg, val) (MMIO32(reg) = (val))

#define REG_SET_BITS(reg, mask)   REG_WRITE((reg), REG_READ(reg) | (mask))
#define REG_CLEAR_BITS(reg, mask) REG_WRITE((reg), REG_READ(reg) & ~(mask))

#define BIT(n)  (1UL << (n))
#define BITS(m, n) (((1UL << ((n) - (m) + 1)) - 1UL) << (m))
```

需要注意：

- `volatile` 防止编译器优化掉寄存器访问。
- 保留位不要随便写 1。
- W1C 寄存器写 1 清标志，写 0 无效。
- RO/WO/RW 访问属性必须按手册来。
- 读改写可能改变不可写位，必要时使用 set/clear 寄存器。
- 位域跨字节时要特别小心。
- 对 DMA 缓冲区和描述符要考虑缓存一致性。

更结构化的方式：

```c
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t STATUS;
    volatile uint32_t DATA;
    volatile uint32_t BAUD;
    volatile uint32_t INT_ENA;
    volatile uint32_t INT_RAW;
    volatile uint32_t INT_CLR;
} uart_regs_t;

#define UART0_REGS ((uart_regs_t *)UART0_BASE)
```

寄存器结构体必须与 TRM 中的 offset 完全一致，不要凭经验排布。

## 每个外设都要按这张清单读

1. **功能框图**
   - 数据从哪里来，到哪里去
   - CPU、FIFO、DMA、时钟、引脚之间的关系

2. **时钟与复位**
   - 外设挂在哪个时钟域
   - 时钟源如何选择
   - 分频寄存器在哪里
   - 复位如何释放

3. **引脚复用**
   - 固定引脚还是可矩阵映射
   - 输入/输出方向
   - 上拉/下拉
   - 驱动能力

4. **寄存器总表**
   - 基地址
   - offset
   - 复位值
   - 访问权限

5. **关键寄存器**
   - 控制寄存器
   - 状态寄存器
   - 数据寄存器
   - 中断使能/状态/清除寄存器
   - DMA 配置寄存器

6. **时序图**
   - 什么时候置位
   - 什么时候等待 busy 清零
   - 什么时候清中断
   - 哪些状态位表示错误

7. **Errata**
   - 很多硬件 bug 正文不写，只在勘误表出现

8. **验证**
   - 寄存器 dump
   - 逻辑分析仪
   - 示波器
   - JTAG 单步

## 推荐学习顺序

### 阶段 0：C 与寄存器基础

必须掌握：

- 指针与强制类型转换
- `volatile`
- 位运算
- 结构体内存布局
- 大小端
- 内存屏障
- 中断服务函数
- DMA 与缓存一致性

练习：

- 写一个 `REG32(base + offset)` 访问框架
- 打印某段寄存器 dump
- 写一个 W1C 标志清除函数
- 写一个位域插入/提取函数

## UART

学习目标：从零实现一个轮询版和中断版串口驱动。

要看的寄存器类型：

- 控制寄存器：使能 TX/RX、字长、校验位、停止位
- 波特率寄存器：分频整数部分、小数部分
- 数据寄存器：TXDATA、RXDATA
- 状态寄存器：TX ready、RX ready、busy、error
- FIFO 寄存器：FIFO 使能、阈值
- 中断寄存器：RX、TX、error、timeout

实践步骤：

1. 找到 UART 基地址。
2. 使能 UART 时钟。
3. 配置 GPIO 复用。
4. 配置波特率。
5. 关闭 FIFO，先做单字节收发。
6. TX 一个字符，用串口助手验证。
7. RX 一个字符，用轮询等待状态位。
8. 加入环形缓冲区。
9. 改成中断接收。
10. 打开 FIFO，配置 RX timeout。
11. 用逻辑分析仪量 TX 波形和波特率。

常见问题：

- 时钟源选错导致波特率不对。
- TX/RX 引脚映射反了。
- 中断标志没清，导致反复进中断。
- 状态寄存器读错位含义。

## I2C / IIC

IIC 就是 I2C。

学习目标：能通过寄存器扫描设备、读写外部芯片寄存器。

要看的寄存器类型：

- 时钟分频寄存器
- 地址寄存器
- 数据寄存器
- 命令寄存器：START、STOP、READ、WRITE、ACK、NACK
- 状态寄存器：busy、ACK fail、arbitration lost、RX full、TX empty
- 中断寄存器
- 超时和总线恢复寄存器

实践步骤：

1. 配置 SDA/SCL 引脚。
2. 使能 I2C 时钟。
3. 设置 SCL 频率，例如 100 kHz。
4. 发送 START。
5. 发送 7-bit 地址 + R/W 位。
6. 检查 ACK。
7. 发送寄存器地址。
8. 读回数据。
9. 发送 STOP。
10. 扫描总线上所有地址。
11. 读某个外部芯片的 ID 寄存器。

常见问题：

- 7-bit 地址和 8-bit 读写地址混淆。
- START/STOP 时序没按状态机执行。
- 没有处理 NACK。
- 没有处理 clock stretching。
- 总线上多个设备地址冲突。
- SDA/SCL 上升沿太慢，上拉不合适。

## SPI

学习目标：理解 CPOL/CPHA、全双工 FIFO 和片选控制。

要看的寄存器类型：

- 控制寄存器：master/slave、CPOL、CPHA、LSB/MSB first
- 时钟寄存器：分频
- 数据寄存器：TXDATA、RXDATA
- FIFO 阈值寄存器
- 状态寄存器：TX empty、RX full、busy
- 片选寄存器：软件 CS 或硬件 CS
- DMA 寄存器

实践步骤：

1. 配置 SCLK、MOSI、MISO、CS 引脚。
2. 设置 master 模式。
3. 设置 Mode 0/1/2/3 中的一种。
4. 设置分频，先低速，例如 1 MHz。
5. MOSI 接 MISO 做 loopback。
6. 发送 `0x5A`，检查是否收到 `0x5A`。
7. 测试四种 SPI mode。
8. 改为软件控制 CS。
9. 接入 SPI Flash，读 JEDEC ID。
10. 用逻辑分析仪看 SCLK、MOSI、MISO、CS。

常见问题：

- CPOL/CPHA 与从机要求不一致。
- CS 极性错。
- 只发了 TX 没同步处理 RX FIFO。
- 分频过大或过小。
- FIFO 没清空导致数据错位。

## CPU / Interrupt / Exception

CPU 部分不要一开始啃完整指令集，先学与驱动相关的部分。

要看的内容：

- reset vector
- exception vector
- 中断控制器
- 中断优先级
- 中断使能和挂起寄存器
- 上下文保存与恢复
- cache
- MMU/MPU
- 内存属性
- timer

如果是 ESP32-S3：

- CPU 是 Xtensa LX7，不是 ARM Cortex-M。
- 外设中断通过 Interrupt Matrix 映射到 CPU。
- 不能直接套用 NVIC/GIC 的 ARM 经验。
- 先学异常向量和中断矩阵，再考虑 cache/MMU。

如果是 ARM 平台：

- Cortex-M 看 NVIC、SysTick、SVC、PendSV、MPU。
- Cortex-A 看 GIC、异常等级、MMU、cache、TLB。

实践步骤：

1. 写一个 timer 中断。
2. 在 ISR 中翻转 GPIO。
3. 用示波器测中断周期和抖动。
4. 制造一个 exception，打印异常原因。
5. 对比中断前后寄存器现场。
6. 打开/关闭 cache，对比 DMA 缓冲区一致性。

## SD / SDIO / MMC

学习目标：理解主机控制器和卡协议之间的关系。

要看的寄存器类型：

- 时钟分频寄存器
- 命令寄存器
- 参数寄存器
- 响应寄存器
- 数据控制寄存器
- 块大小/块计数寄存器
- 状态寄存器
- 中断寄存器
- DMA 描述符寄存器
- card detect / write protect 状态

协议流程：

1. 卡上电。
2. 发送 CMD0 进入 idle 状态。
3. 发送 CMD8 检查电压。
4. 循环发送 ACMD41 完成初始化。
5. 读取 CID/CSD。
6. 获取 RCA。
7. 选择卡。
8. 设置总线宽度。
9. 读单块 CMD17。
10. 写单块 CMD24。
11. 多块读写和 DMA。

ESP32-S3-Korvo-2 上的 microSD：

- DATA0 = GPIO4
- CMD = GPIO7
- CLK = GPIO15
- 官方说明是一线模式

不要直接照搬四线 SDMMC 示例。

## PCIe

ESP32-S3 没有 PCIe，ESP32-S3-Korvo-2 也没有 PCIe。

如果要学 PCIe，需要换平台，例如：

- RK3399 / RK3568
- i.MX8 / i.MX6Q
- x86 + QEMU virt machine
- 带 PCIe 的 SoC 开发板

PCIe 学习重点：

- ECAM 配置空间访问
- Vendor ID / Device ID
- Class Code
- BAR0~BAR5
- Command寄存器：IO space、Memory space、Bus Master
- MSI / MSI-X
- capability structure
- link training
- enumeration
- DMA 和 IOMMU
- Linux `struct pci_dev` 只是软件封装，底层仍是配置空间寄存器

实践路线：

1. 读取总线 0、设备 0、功能 0 的配置空间。
2. 枚举所有 vendor/device ID。
3. 解析 BAR，理解 memory window。
4. 打开 Bus Master。
5. 映射 BAR 到用户空间或内核虚拟地址。
6. 触发一次 MSI 中断。
7. 做一次 DMA 读写。
8. 对照 Linux PCI 子系统源码。

## ESP32-S3-Korvo-2 适配说明

这块板适合练：

- GPIO / IOMUX
- UART
- I2C
- SPI
- I2S
- SDMMC 一线模式
- 摄像头 DVP
- LCD SPI
- 中断矩阵
- GDMA

这块板不适合练：

- PCIe
- ARM NVIC/GIC
- ARM MMU/MPU

关键板级信号：

| 功能 | 引脚 |
|---|---|
| UART0 RX | RXD0，模组管脚 36 |
| UART0 TX | TXD0，模组管脚 37 |
| I2C SCL | GPIO18 |
| I2C SDA | GPIO17 |
| I2S MCLK | GPIO16 |
| I2S BCLK/SCLK | GPIO9 |
| I2S LRCK/WS | GPIO45 |
| ES8311 DSDIN | GPIO8 |
| ES7210 SDOUT | GPIO10 |
| microSD DATA0 | GPIO4 |
| microSD CMD | GPIO7 |
| microSD CLK | GPIO15 |
| LCD SPI SDA | GPIO0 |
| LCD SPI DC | GPIO2 |
| LCD SPI CLK | GPIO1 |
| PA_CTRL | GPIO48 |

注意事项：

- SPI0/1 通常给 Flash/cache 使用，不要拿来练普通 SPI。
- GPIO0 同时是 BOOT_KEY，修改前要考虑启动影响。
- I2C 上挂了多个设备，扫到多个地址是正常的。
- ES8311/ES7210 共用 MCLK/BCLK/LRCK，配置时可能互相影响。
- 音频部分还涉及外部芯片 datasheet，不只是 ESP32-S3 TRM。

## 推荐练习项目

1. **寄存器版 UART echo**
   - 成功标志：PC 串口能回显，逻辑分析仪能看到正确波特率。

2. **寄存器版 I2C 扫描**
   - 成功标志：能扫到板上音频 codec 或 IO 扩展器地址。

3. **寄存器版 SPI loopback**
   - 成功标志：MOSI 接 MISO，发送什么收回什么。

4. **GPIO 中断 + timer**
   - 成功标志：中断触发点能被示波器捕捉。

5. **I2S sine 输出**
   - 成功标志：MCLK/BCLK/LRCK/DOUT 四路波形正确。

6. **microSD 单块读取**
   - 成功标志：能从卡中读出预期的 512 字节。

7. **GDMA 串联**
   - 成功标志：UART/SPI/I2S 不再靠 CPU 逐字节搬运。

8. **PCIe 枚举实验**
   - 成功标志：在另一个平台上解析配置空间和 BAR。

## 最终学习方法

每学一个外设，都重复这个闭环：

```text
读框图 → 查时钟复位 → 查引脚复用 → 列寄存器表
→ 写最小驱动 → dump 寄存器 → 抓波形 → 对照 errata
```

不要以“能不能调通 SDK API”为成功标准。

真正的成功标准是：

```text
你能解释每一个关键寄存器为什么这么写，
并且能用仪器看到硬件确实按你的配置工作。
```
