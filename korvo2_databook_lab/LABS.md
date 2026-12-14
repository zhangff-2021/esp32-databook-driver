# Databook 实验清单

## Lab 00：寄存器访问基础

目标：

- 理解 `volatile`
- 理解 MMIO
- 理解位域读写
- 理解 W1C / RO / WO / RW 区别

步骤：

1. 阅读 `main.c` 中的 MMIO 宏。
2. 确认没有调用任何外设 API。
3. 编译并烧录。
4. 观察串口打印的实验计划和板级信号。

完成标准：

- 工程能编译、烧录、打印日志。
- 能解释为什么寄存器指针必须加 `volatile`。

## Lab 01：UART 寄存器级 TX/RX

目标：

- 不调用 UART 驱动 API。
- 通过 TRM 找到 UART 寄存器。
- 配置波特率、数据位、FIFO、TX/RX。

需要从 TRM 查找：

- UART0 基地址
- 时钟使能寄存器
- UART 复位控制
- GPIO 复用 / GPIO Matrix 配置寄存器
- baud rate 分频寄存器
- TXDATA / RXDATA
- TX ready / RX ready 状态位
- FIFO 使能和阈值寄存器

步骤：

1. 查 UART0 基地址并填入 `main.c`。
2. dump UART 寄存器复位值。
3. 使能 UART0 时钟。
4. 配置 TXD0 / RXD0 管脚。
5. 配置 115200 波特率。
6. 写 TXDATA，发送字符 `A`。
7. 用串口助手确认收到 `A`。
8. 轮询 RX ready，收到字符后回显。
9. 用逻辑分析仪测 TX 波形，确认波特率。

完成标准：

- PC 串口能回显。
- 能解释波特率寄存器每个分频字段。
- 示波器/逻辑分析仪测到的波特率与配置一致。

## Lab 02：I2C 寄存器扫描

目标：

- 不调用 I2C 驱动 API。
- 用寄存器产生 START / STOP / ACK 检查流程。
- 扫描 ESP32-S3-Korvo-2 板上的 I2C 设备。

关键信号：

- SCL：GPIO18
- SDA：GPIO17

需要从 TRM 查找：

- I2C0 基地址
- SCL / SDA 周期寄存器
- START 命令位
- STOP 命令位
- TXDATA / RXDATA
- ACK fail 标志
- BUSY 标志
- FIFO 状态位

步骤：

1. 配置 GPIO18 / GPIO17 的 I2C 信号路由。
2. 设置 I2C 主机模式。
3. 设置 SCL 为 100 kHz。
4. 对地址 `1..127` 执行扫描：
   - START
   - 发送 `addr << 1`
   - 等待 ACK / ACK fail
   - STOP
5. 打印ACK成功的地址。
6. 用逻辑分析仪看 SCL / SDA。

完成标准：

- 至少扫描到一个板上 I2C 设备。
- 能解释 7-bit 地址与 8-bit 读写地址的区别。

## Lab 03：读取 ES8311 ID

目标：

- 通过寄存器级 I2C 读 ES8311 ID。

步骤：

1. 从 ES8311 datasheet 找到 I2C 地址。
2. 从 ES8311 datasheet 找到 ID 寄存器地址。
3. 执行 I2C 读寄存器流程：
   - START
   - 写 ES8311 地址
   - 写寄存器地址
   - Repeated START
   - 读 ES8311 地址
   - 读数据
   - STOP
4. 打印读到的 ID。
5. 与 datasheet 期望值对比。

完成标准：

- ID 读值稳定。
- 能说明读寄存器每一步对应的 I2C 时序。

## Lab 04：I2S 输出正弦波

目标：

- 不调用 I2S 驱动 API。
- 用寄存器配置 I2S master 输出。
- 先只验证数字波形，不关心声音。

关键信号：

- MCLK：GPIO16
- SCLK/BCLK：GPIO9
- LRCK/WS：GPIO45
- DOUT：GPIO8

建议参数：

```text
Fs = 48000 Hz
MCLK = 12.288 MHz
BCLK = 1.536 MHz
LRCK = 48 kHz
data width = 16 bit
slot = stereo
format = I2S Philips
```

步骤：

1. 从 TRM 查 I2S0 基地址。
2. 配置 master TX 模式。
3. 配置 16-bit stereo。
4. 配置 MCLK/BCLK/LRCK 分频。
5. 通过 GPIO Matrix 输出四路信号。
6. 生成 1 kHz 16-bit sine buffer。
7. 轮询 TX FIFO，循环写数据。
8. 用示波器量四路信号。

完成标准：

- MCLK = 12.288 MHz。
- BCLK = 1.536 MHz。
- LRCK = 48 kHz。
- DOUT 有连续数据。

## Lab 05：配置 ES8311

目标：

- 通过 I2C 写 ES8311 寄存器。
- 让 ES8311 接收 ESP32-S3 输出的 I2S 数据。

步骤：

1. 软件复位 ES8311。
2. 配置 master/slave 模式为 slave。
3. 配置采样率 48 kHz。
4. 配置 16-bit I2S 格式。
5. 配置 DAC power。
6. 设置音量。
7. 取消 mute。
8. 每写一组寄存器后读回确认。

完成标准：

- 关键寄存器读回值与写入意图一致。
- I2S 参数与 ES8311 配置一致。

## Lab 06：打开功放并听声音

目标：

- 打开 NS4150 功放。
- 扬声器听到 1 kHz sine。

关键信号：

- PA_CTRL：GPIO48

步骤：

1. 查原理图确认 PA_CTRL 有效电平。
2. 寄存器配置 GPIO48 为输出。
3. 拉到有效电平。
4. 设置 ES8311 音量为中等。
5. 持续发送 sine buffer。
6. 接扬声器听声音。

完成标准：

- 扬声器稳定播放 1 kHz。
- 无杂音、无断续。

## Lab 07：中断和 DMA

目标：

- 从轮询改为中断/DMA。
- 理解 ESP32-S3 Interrupt Matrix 和 GDMA。

步骤：

1. 配置外设中断源。
2. 通过 Interrupt Matrix 映射到 CPU。
3. 写 ISR。
4. ISR 中只清标志和置位事件。
5. 用 GDMA 描述符搬运 I2S 数据。
6. 对比 CPU 占用和声音连续性。

完成标准：

- 不再靠 CPU 轮询 TX FIFO。
- 长时间播放没有 underrun。
