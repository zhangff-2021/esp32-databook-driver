# esp32-databook-driver

一个用于学习**基于硬件 Databook / TRM 的驱动开发**的实验仓库。

目标不是熟练调用某个 SDK API，而是走通完整闭环：

```text
读 Databook / TRM
    ↓
找到寄存器地址、位域、复位值和访问属性
    ↓
配置时钟、复位、引脚复用、中断、DMA
    ↓
用 C 语言volatile / 位操作 / MMIO 写最小驱动
    ↓
用寄存器 dump、示波器、逻辑分析仪验证硬件行为
```

SDK 和成熟驱动只作为参考答案，用来交叉验证“手册上的寄存器最终是怎么被写进去的”。

## 项目目标

围绕硬件 Databook 学习常见外设的寄存器级开发，包括：

- UART：波特率分频、TX/RX FIFO、状态位、中断
- I2C / IIC：START/STOP、ACK/NACK、地址帧、时钟与超时
- SPI：CPOL/CPHA、时钟分频、片选、全双工 FIFO
- CPU / Interrupt：中断矩阵、异常向量、上下文保存、cache
- SD / SDIO：主机控制器、卡初始化流程、块读写和 DMA
- PCIe：配置空间、BAR、MSI/MSI-X、枚举和 DMA（需使用支持 PCIe 的平台）

当前主力平台是 **ESP32-S3-Korvo-2 V3.1**，代码实验位于 `korvo2_databook_lab/`。

> 重要边界：ESP32-S3 是 Xtensa LX7 双核，不是 ARM Cortex-M；ESP32-S3 没有 PCIe 控制器。因此本板可学习 UART、I2C、SPI、CPU 中断、SDMMC 等，PCIe 需要换用其他 SoC / 开发板。

## 仓库结构

```text
.
├── README.md                              # 仓库总览
├── Databook驱动开发学习指南.md               # 通用学习路径
├── 硬件Databook学习路线_非SDK版.md            # 不依赖特定 SDK 的方法论
├── ESP32-S3_Databook学习路线.md              # ESP32-S3 平台学习路线
├── ESP32-S3-Korvo-2_Databook实践路线.md       # Korvo-2 板卡信号与外设映射
└── korvo2_databook_lab/                    # ESP32-S3-Korvo-2 寄存器实验工程
    ├── README.md                          # 子工程说明
    ├── LABS.md                            # 实验清单与完成标准
    ├── main/
    │   ├── main.c                         # 实验入口
    │   ├── mmio.h                         # MMIO 与位操作宏
    │   ├── uart_reg_lab.c/.h              # UART 寄存器实验
    │   └── i2c_reg_scan.c/.h              # I2C 寄存器扫描实验
    ├── CMakeLists.txt
    └── sdkconfig
```

构建产物（`build/`、`sdkconfig.old`、`managed_components/` 等）已在 `.gitignore` 中忽略。

## 实验工程

`korvo2_databook_lab/` 是寄存器级实验工程：

- 不调用 ESP-IDF 外设驱动 API，例如 `driver/uart.h`、`driver/i2c_master.h`、`driver/gpio.h`
- 不使用 ESP-ADF codec API
- 只使用 MMIO、位操作、寄存器 dump 和仪器验证
- ESP-IDF 仅用于编译、烧录和串口 monitor

当前已实现：

- Lab 00：MMIO、位操作和寄存器访问基础
- Lab 01：UART 寄存器级 TX/RX 与串口回显
- Lab 02：I2C 寄存器级总线扫描

后续实验和完成标准见 [`korvo2_databook_lab/LABS.md`](korvo2_databook_lab/LABS.md)。

寄存器级驱动的详细推导过程：

- [`korvo2_databook_lab/LAB01_DRIVER_WALKTHROUGH.md`](korvo2_databook_lab/LAB01_DRIVER_WALKTHROUGH.md)：从 UART TRM 寄存器表、位域、FIFO 状态到收发函数。
- [`korvo2_databook_lab/LAB02_DRIVER_WALKTHROUGH.md`](korvo2_databook_lab/LAB02_DRIVER_WALKTHROUGH.md)：从 I2C clock/reset、GPIO Matrix、COMD 命令到 ACK 扫描驱动。
- [`korvo2_databook_lab/DATABOOK_UART_SDK.md`](korvo2_databook_lab/DATABOOK_UART_SDK.md)：UART 寄存器 SDK 组件说明。

## 快速开始

需要本地安装 ESP-IDF，并已配置好 Python 环境与串口驱动。

```powershell
cd korvo2_databook_lab

idf.py set-target esp32s3
idf.py build
idf.py -p COM12 flash monitor
```

把 `COM12` 替换成实际串口号。退出 monitor 使用 `Ctrl + ]`。

更多烧录和按键进入下载模式的说明见 [`korvo2_databook_lab/README.md`](korvo2_databook_lab/README.md)。

## 学习方法

每个外设都按同一套模板推进：

1. 在板卡用户指南中找到外设连接到哪些 GPIO。
2. 在 ESP32-S3 TRM 中找到对应章节，列出关键寄存器及位域。
3. 检查时钟、复位、引脚复用、中断和 DMA 路径。
4. 写最小驱动，先轮询再中断，最后接入 DMA。
5. dump 寄存器并与复位值、写入值逐项对比。
6. 用逻辑分析仪或示波器验证 SCL/SDA、TX/RX、SPI、I2S、SD 等实际波形。
7. 对照 ESP-IDF 的 `driver/`、`hal/`、`soc/` 实现，确认自己的理解。

## 参考资料

- [ESP32-S3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)
- [ESP32-S3 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf)
- [`ESP32-S3_TRM导读与精读路线.md`](ESP32-S3_TRM导读与精读路线.md)：仓库内中文 TRM 导读、页码索引和寄存器阅读模板
- [ESP32-S3 Hardware Design Guidelines](https://www.espressif.com/sites/default/files/documentation/esp32-s3_hardware_design_guidelines_en.pdf)
- [ESP32-S3 Programming Guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/index.html)
- [ESP32-S3-Korvo-2 用户指南](https://docs.espressif.com/projects/esp-adf/zh_CN/latest/multimedia-boards/dev-boards/user-guide-esp32-s3-korvo-2.html)
- [ESP-IDF 源码](https://github.com/espressif/esp-idf)

## 成功标准

不是“API 调通了”，而是：

```text
能解释每一个关键寄存器为什么这么写，
并且能用仪器看到硬件确实按你的配置工作。
```
