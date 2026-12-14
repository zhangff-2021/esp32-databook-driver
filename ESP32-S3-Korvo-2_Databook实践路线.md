# ESP32-S3-Korvo-2 Databook 实践路线

参考页面：https://docs.espressif.com/projects/esp-adf/zh_CN/latest/multimedia-boards/dev-boards/user-guide-esp32-s3-korvo-2.html

## 板卡定位

ESP32-S3-Korvo-2 V3.1 不是普通“最小系统板”，而是一块音频/多媒体开发板。它板载：
- ESP32-S3-WROOM-1（Wi-Fi + BLE，Xtensa LX7 双核）
- ES8311 单声道音频编解码器（I2S + I2C）
- ES7210 四通道音频 ADC（I2S + I2C）
- NS4150 D 类功放
- 双麦克风阵列、扬声器接口、AEC 回声参考电路
- microSD 卡槽（一线模式）
- 摄像头 FPC 连接器（DVP 并行接口 + SCCB/I2C）
- LCD FPC 连接器（SPI + I2C 触摸 + IO 扩展器）
- 6 个功能按键、2 个 LED、CP2102N USB-UART 桥
- 电池接口、充电管理、独立模拟/数字供电

因此学习 Databook 时，重点不是只看 ESP32-S3 内部外设，还要看“ESP32-S3 如何连接板上外部芯片”。

## 这块板最适合练哪些外设

### 推荐顺序

1. **GPIO / IOMUX / 中断**
   - 按键：6 个功能键复用到 IO5，可能通过电阻网络或专用检测方式实现
   - LED：由 IO 扩展器 P6/P7 控制
   - 练习：点灯、读按键、GPIO 中断

2. **UART**
   - UART0 通过 CP2102N 接到 USB，用于下载和日志
   - RXD0 / TXD0 分别对应模组管脚 36/37
   - 练习：UART echo、改波特率、观察 FIFO 与中断

3. **I2C**
   - 板上公共 I2C：GPIO17 = SDA，GPIO18 = CLK/SCL
   - 挂载设备：ES8311、ES7210、摄像头 SCCB、LCD 触摸、IO 扩展器
   - 练习：I2C 扫描、读写 ES8311 寄存器、理解地址冲突和总线复用

4. **I2S**
   - ES8311：MCLK = GPIO16，SCLK = GPIO9，LRCK = GPIO45，DSDIN = GPIO8
   - ES7210：MCLK = GPIO16，SCLK = GPIO9，LRCK = GPIO45，SDOUT = GPIO10
   - 练习：播放正弦波、采集麦克风数据、理解主从时钟关系

5. **SDMMC（microSD）**
   - 数据线 DATA0 = GPIO4，命令线 CMD = GPIO7，时钟 CLK = GPIO15
   - 官方说明为“一线模式”
   - 练习：卡检测、初始化、读扇区、挂载文件系统

6. **摄像头 DVP**
   - PCLK = GPIO11，VSYNC = GPIO21，HREF = GPIO38，XCLK = GPIO40
   - 数据位：D2 = GPIO13，D3 = GPIO47，D4 = GPIO14，D5 = GPIO3，D6 = GPIO12，D7 = GPIO42，D8 = GPIO41，D9 = GPIO39
   - SCCB：SIOD = GPIO17，SIOC = GPIO18（与板载 I2C 共用）
   - 练习：读取摄像头 ID、配置分辨率、抓取一帧图像

7. **SPI / LCD**
   - LCD_SPI_SDA = GPIO0，LCD_SPI_DC = GPIO2，LCD_SPI_CLK = GPIO1
   - LCD_RST / LCD_CS / LCD_CTRL 经 IO 扩展器 P2/P3/P1 控制
   - 触摸：TP_I2C_SDA = GPIO17，TP_I2C_CLK = GPIO18，TP_INT = IO 扩展器 P4
   - 注意：GPIO0 同时是 BOOT_KEY，操作前要理解启动模式影响

## 关键引脚速查

| 功能 | ESP32-S3 引脚 |
|---|---|
| UART0 RX | RXD0 / 模组管脚 36 |
| UART0 TX | TXD0 / 模组管脚 37 |
| I2C SCL | GPIO18 |
| I2C SDA | GPIO17 |
| I2S MCLK | GPIO16 |
| I2S SCLK | GPIO9 |
| I2S LRCK | GPIO45 |
| ES8311 DSDIN | GPIO8 |
| ES7210 SDOUT | GPIO10 |
| microSD DATA0 | GPIO4 |
| microSD CMD | GPIO7 |
| microSD CLK | GPIO15 |
| PA_CTRL | GPIO48 |
| BAT_MEAS_ADC | GPIO6 |
| LCD SPI SDA | GPIO0 |
| LCD SPI DC | GPIO2 |
| LCD SPI CLK | GPIO1 |
| 摄像头 XCLK | GPIO40 |
| 摄像头 PCLK | GPIO11 |
| 摄像头 VSYNC | GPIO21 |
| 摄像头 HREF | GPIO38 |

IO 扩展器：

| 扩展器管脚 | 用途 |
|---|---|
| P1 | LCD_CTRL |
| P2 | LCD_RST |
| P3 | LCD_CS |
| P4 | TP_INT |
| P5 | PERI_PWR_ON |
| P6 | LED1 |
| P7 | LED2 |

## 文档阅读组合

学这块板时，至少同时打开三类文档：

1. **ESP32-S3 技术参考手册（TRM）**
   - 看 UART / I2C / I2S / SDMMC / GPIO / Interrupt Matrix / GDMA 章节
   - 用于理解 ESP32-S3 内部外设寄存器和时序

2. **ESP32-S3-Korvo-2 V3.1 用户指南**
   - 看管脚分配、供电、连接器、测试点
   - 用于理解“内部外设接到板子哪里”

3. **外部芯片数据手册**
   - ES8311 datasheet：音频编解码器寄存器、I2C 地址、I2S 格式
   - ES7210 datasheet：ADC 配置、I2S TDM 格式
   - CP2102N datasheet：USB-UART 桥（一般不必深究）
   - 摄像头模组 datasheet：ID 寄存器、输出格式、时序
   - IO 扩展器 datasheet：I2C 地址、寄存器

## 针对这块板的学习方法

每学一个外设，按下面顺序做：

1. 在用户指南里找到“这个外设接在哪些 GPIO”
2. 在 ESP32-S3 TRM 里找到对应外设章节，列出关键寄存器
3. 在 ESP-IDF / ESP-ADF 中找到配套驱动
4. 用逻辑分析仪测实际波形：SCL/SDA、I2S 的 MCLK/SCLK/LRCK/SDOUT、microSD 的 CLK/CMD/DATA0
5. 记录“接口信号 → GPIO → 寄存器配置 → 实际波形”

## 第一个最合适的综合实验

建议做 **ES8311 音频播放 + I2C 寄存器读取**：

1. 通过 I2C 扫描确认 ES8311 设备地址
2. 读 ES8311 ID 寄存器，确认芯片在线
3. 配置 ES8311 的采样率、位宽、I2S 模式
4. 用 ESP32-S3 I2S 输出一段正弦波到 DSDIN（GPIO8）
5. 用示波器检查 MCLK/SCLK/LRCK/DSDIN
6. 接上扬声器，听是否有声音

这个实验同时覆盖：I2C、I2S、GPIO 复用、外部芯片 databook、时钟配置、硬件验证。

## 注意事项

- UART0 同时承担下载和日志，不要随意改 UART0 引脚。
- I2C 总线上挂了多个设备，扫描和读写时注意地址冲突。
- ES8311 / ES7210 共用 I2S 的 MCLK/SCLK/LRCK，配置时容易互相影响。
- microSD 在 V3.1 采用一线模式，不能直接照搬四线 SDMMC 示例。
- LCD 使用 GPIO0，而 GPIO0 也是 BOOT_KEY，操作时要避免影响启动。
- ESP32-S3 没有 PCIe；这块板也没有 PCIe 接口。
