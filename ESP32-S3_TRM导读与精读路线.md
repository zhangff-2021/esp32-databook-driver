# ESP32-S3 中文 TRM 导读与精读路线

本文针对仓库中的 `esp32-s3_technical_reference_manual_cn.pdf`（版本 1.8，共 1438 个 PDF 页面），目标不是把你带从头到尾读一遍，而是建立一套**查手册 → 建寄存器表 → 写代码 → 验证波形**的闭环。

配套实验在 `korvo2_databook_lab/`。建议把本文当作索引：先读方法，再按实验跳转指定页。

## 0. 先建立正确认知

### 这本书是什么

这是 Technical Reference Manual（TRM），不是 Datasheet，也不是 ESP-IDF API 文档：

| 文档类型 | 主要回答什么 |
|---|---|
| Datasheet | 引脚、封装、电气特性、工作条件 |
| TRM | 外设框图、时钟复位、寄存器、中断、DMA、时序 |
| ESP-IDF 文档 | API 怎么调用 |
| ESP-IDF 源码 | API 最终如何写寄存器 |
| Errata | 已知硬件缺陷和工作绕法 |

你现在的目标是寄存器级驱动，所以主战场是 TRM，ESP-IDF 源码只作为交叉验证。

### ESP32-S3 的三个特殊点

- CPU 是 **Xtensa LX7 双核**，不是 ARM Cortex-M，不要直接套用 STM32/NVIC 经验。
- 外设信号经过 **GPIO Matrix / IO MUX**，引脚不是简单固定映射。
- 中断经过 **Interrupt Matrix** 路由到 CPU，DMA 主要是 **GDMA**，不是每个外设各有一套私有 DMA。

### 不要从头顺读

1438 页里，有大量指令编码、安全加速器和寄存器重复描述。初学阶段只精读以下路径：

```text
Sys/GPIO/Interrupt/GDMA（公共基础）
    ↓
UART（建立第一个闭环）
    ↓
I2C（理解命令序列与状态机）
    ↓
SPI / I2S（按项目需要二选一）
    ↓
SDMMC / USB / 定时器 / 模拟外设（按需）
```

## 1. PDF 页面与手册页码

本文使用 PDF 阅读器显示的页码，从 1 开始计数。这个 PDF 的正文页脚页码与 PDF 阅读器页码基本一致，例如 UART 从 PDF 第 881 页开始，页脚也是 881；但目录、图表列表和部分书签存在偏移，因此请以 PDF 阅读器的页码跳转为准。

PDF 自身带有完整书签。打开 PDF 后，用书签导航比全文搜索更可靠；全文搜索受中文字体编码影响，很多中文词搜不到，但英文缩写、寄存器名和章节号仍可搜索。

## 2. 全局地图：先看哪些页

### 公共基础

| 主题 | PDF 起始页 | 首次精读范围 | 为什么重要 |
|---|---:|---:|---|
| 系统和存储器 | 383 | 383–392 | 地址映射、外设地址空间、Cache |
| IO MUX 和 GPIO Matrix | 450 | 450–455，478–502 | 输入/输出矩阵是 ESP32-S3 的入门门槛 |
| 复位和时钟 | 503 | 503–509 | 外设 clock gate / reset 通用套路 |
| Boot 控制 | 510 | 510–514 | 理解下载模式、strapping、日志口 |
| Interrupt Matrix | 515 | 515–522，531–540 | 外设中断如何路由到 CPU |
| GDMA | 345 | 345–354，355–381 | 链表、in/out link、传输完成中断 |
| 附录：访问类型 | 1428 | 1428–1432 | RO/WO/WT/W1C/SS/SC 等符号 |

### 通讯接口

| 外设 | 章节 | 功能描述 | 编程/配置流程 | 寄存器列表 | 寄存器详解 |
|---|---:|---:|---:|---:|---:|
| UART | 26，PDF 881 | 883 | 893 | 898 | 901 |
| I2C | 27，PDF 935 | 938 | 945 | 963 | 965 |
| I2S | 28，PDF 983 | 984–1001 | 1000 | 1002 | 1003 |
| LCD/Camera | 29，PDF 1020 | 1020–1032 | 1028 | 1033 | 1033 |
| SPI | 30，PDF 1047 | 1050–1086 | 1056/1070 | 1089 | 1090 |
| TWAI | 31，PDF 1121 | 1121–1142 | — | 1144 | 1145 |
| USB OTG | 32，PDF 1157 | 1158–1169 | — | — | 1170 |
| USB Serial/JTAG | 33，PDF 1171 | 1172–1180 | — | 1181 | 1182 |
| SD/MMC Host | 34，PDF 1195 | 1197–1206 | 1204 | 1207 | 1209 |
| LEDC | 35，PDF 1233 | 1233–1238 | — | 1239 | 1241 |
| MCPWM | 36，PDF 1247 | 1249–1276 | — | 1277 | 1280 |
| RMT | 37，PDF 1330 | 1330–1337 | — | 1338 | 1340 |
| PCNT | 38，PDF 1353 | 1354–1358 | — | 1359 | 1360 |

### 模拟与低功耗

| 主题 | PDF 起始页 | 备注 |
|---|---:|---|
| ULP-FSM / ULP-RISC-V | 295 | 低功耗实验再读 |
| RTC I2C | 315 | 与数字 I2C 控制器不是一回事 |
| 低功耗管理 RTC_CNTL | 541 | 睡眠唤醒、RTC 时钟 |
| 系统定时器 SYSTIMER | 605 | 通用定时和调度 |
| 定时器组 TIMG | 625 | 看门狗、周期中断 |
| 片上传感器与模拟处理 | 1367 | 触摸、SAR ADC、温度传感器 |

## 3. 一页寄存器表怎么读

以 UART 寄存器详解 PDF 901 页为例，一个寄存器通常按下面结构读：

```text
Register 26.1. UART_FIFO_REG (0x0000)
    [31:8] reserved / 复位值 0
    [7:0]  UART_RXFIFO_RD_BYTE / 复位值 0
```

按固定顺序提四个问题：

1. **地址**：`0x0000` 是相对外设基地址的偏移，不是 MCU 的线性地址。完整地址是 `UARTn_BASE + 0x0000`。
2. **位域**：`[7:0]` 才是有效位，其他位可能是 reserved。不能把整个 32 位数当成一个字段。
3. **复位值**：用于上电后寄存器 dump 的对照；也能发现“外设时钟没开/复位没释放”这类问题。
4. **访问类型**：`R/W`、`RO`、`WT`、`W1C` 等决定能不能读改写。

### 访问类型速记

| 类型 | 含义 | 常见坑 |
|---|---|---|
| RO | 只读 | 写入无效 |
| WO | 只写 | 读回不一定是写入值 |
| WT | 写触发 | 写 1 产生一次动作，不能按状态位理解 |
| W1C | 写 1 清零 | 清零寄存器不要用普通 read-modify-write |
| R/W | 普通读写 | 仍要检查保留位和同寄存器其他字段 |
| SS / SC | set / clear 别名 | 写 1 置位或清位，写 0 通常无效果 |
| RF / WF | FIFO 读/写端口 | 每次访问会改变 FIFO 指针 |
| varies | 按位定义不同 | 必须回到寄存器详解逐位看 |

详见 PDF 1428–1432 页的词汇列表和保留域配置说明。

### 保留域规则

修改寄存器中的某个字段时：

- 不要给保留位写 1；
- 最稳妥的是读回原值，只替换目标字段；
- 如果手册明确要求固定写复位值，就整寄存器按文档写；
- 不要假设保留位永远是 0。

PDF 1431 页专门讲保留域，后续所有位操作都应遵守这一页。

## 4. 外设驱动的通用六步法

每学一个新外设，都按下面模板做一张表。不要先写 C 函数。

| 步骤 | 要回答的问题 | 在 TRM 中看什么 |
|---|---|---|
| 1. 框图 | 数据从哪来、经哪去 | 架构/功能框图 |
| 2. 时钟复位 | clock gate 和 reset 在哪 | 复位和时钟章节、SYSTEM 寄存器 |
| 3. 引脚路由 | 信号走 IO MUX 还是 GPIO Matrix | GPIO 章节的信号索引表 |
| 4. 配置寄存器 | 模式、数据格式、波特率、FIFO 阈值 | 寄存器列表 + 详解 |
| 5. 状态与中断 | 怎么判断完成/出错/可读写 | 状态寄存器、中断章节 |
| 6. DMA | 是否有数据搬运路径 | GDMA + 外设 DMA 配置流程 |

最后沉淀成一张工程表：

```text
外设基地址：
寄存器偏移：
关键位域：
访问类型：
复位值：
依赖GPIO/信号索引：
依赖时钟/复位位：
启动动作：
完成/错误状态：
清标志方式：
```

这张表比 API 调用更接近驱动本质。

## 5. 导读实战一：UART

### 精读顺序

| 顺序 | PDF 页 | 内容 | 阅读目标 |
|---:|---:|---|---|
| 1 | 881 | 概述和特性 | 知道 ESP32-S3 有 UART0/1/2，支持 FIFO/GDMA |
| 2 | 882 | UART 架构 | 理解 TX/RX FIFO、Core、寄存器时钟域 |
| 3 | 883–892 | 功能描述 | 逐项看时钟复位、数据格式、中断、回环 |
| 4 | 893–897 | 编程流程 | 分清同步/静态/立即寄存器 |
| 5 | 898–900 | 寄存器列表 | 抄偏移和访问类型 |
| 6 | 901–918 | 寄存器详解 | 只看当前驱动用到的寄存器 |
| 7 | 450–455 | GPIO Matrix | 理解 TX/RX 信号如何到引脚 |
| 8 | 503–509 | 复位时钟 | 理解 PERIP_CLK_EN / PERIP_RST_EN |

### 抓住这些寄存器

| 寄存器 | 偏移 | 作用 |
|---|---:|---|
| `UART_FIFO_REG` | `0x00` | TX 写入口 / RX 读出口 |
| `UART_INT_RAW_REG` | `0x04` | 原始中断状态 |
| `UART_INT_ST_REG` | `0x08` | 屏蔽后的中断状态 |
| `UART_INT_ENA_REG` | `0x0c` | 中断使能 |
| `UART_INT_CLR_REG` | `0x10` | 写 1 清中断 |
| `UART_CLKDIV_REG` | `0x14` | 波特率分频 |
| `UART_STATUS_REG` | `0x1c` | TX/RX FIFO 计数、引脚电平 |
| `UART_CONF0_REG` | `0x20` | 数据位、停止位、校验、FIFO 复位 |
| `UART_CLK_CONF_REG` | `0x78` | 时钟源、分频、core 复位 |

### 与代码的对应关系

先读 `korvo2_databook_lab/LAB01_DRIVER_WALKTHROUGH.md`，再看 `korvo2_databook_lab/components/databook_uart/databook_uart.c`：

- `volatile uint32_t *`：防止编译器删除或重排必要的 MMIO 访问。
- `UART_FIFO_REG`：同一个地址，写是 TX FIFO，读是 RX FIFO。
- `UART_STATUS_REG[9:0]`：RX FIFO 已有字节数。
- `UART_STATUS_REG[25:16]`：TX FIFO 已有字节数。
- `UART_CONF0_REG[17]`：RX FIFO 复位位；置 1 后还要写 0 释放。
- `UART_INT_CLR_REG`：WT/W1C 语义，写 1 是动作。
- `set_baudrate()`：把时钟源频率、整数/小数分频和 `SCLK_DIV` 组合成实际波特率。

### Lab 01 的理解标准

你能不查代码回答下面五个问题，才算读懂：

1. 为什么寄存器指针必须加 `volatile`？
2. 为什么 `INT_ST` 与 `INT_RAW` 不是一回事？
3. 为什么 `INT_CLR` 不能简单 read-modify-write？
4. 为什么 FIFO reset 必须先置 1 再清 0？
5. 输入时钟 80 MHz 如何变成 115200 波特率？

## 6. 导读实战二：I2C

### 精读顺序

| 顺序 | PDF 页 | 内容 | 阅读目标 |
|---:|---:|---|---|
| 1 | 935 | 概述/特性 | 记住开漏、100k/400k、7/10 位寻址 |
| 2 | 938–940 | 时钟、滤波、时钟拉伸、开漏 | 理解数字控制器与物理总线的差别 |
| 3 | 940–944 | 时序参数、超时、命令、FIFO | 建立“命令序列”概念 |
| 4 | 945–960 | 8 个编程示例 | 精读 945–946 和 952–953，其余对照看 |
| 5 | 961 | 中断 | 区分 NACK、timeout、TRANS_COMPLETE |
| 6 | 963–964 | 寄存器列表 | 抄偏移和访问类型 |
| 7 | 965–982 | 寄存器详解 | 只精读 CTR/SR/CLKDIV/COMDx/DATA/INT_RAW |

### 核心链条

```text
7-bit 设备地址
    ↓ 左移 1 位，最低位放 R/W
线上 8-bit 地址帧
    ↓
START/RESTART
    ↓
COMD 命令序列
    ↓
TX FIFO 出数据 / RX FIFO 收数据
    ↓
INT_RAW / SR 判断 ACK、NACK、BUSY、timeout
```

例如 ES8311 的 7-bit 地址是 `0x18`：

```text
写方向 = 0x18 << 1       = 0x30
读方向 = (0x18 << 1)|1   = 0x31
```

`0x30` 和 `0x31` 不是两个设备，而是同一设备的读写方向。

### 与代码的对应关系

先读 `korvo2_databook_lab/LAB02_DRIVER_WALKTHROUGH.md`，再看 `korvo2_databook_lab/components/databook_i2c/databook_i2c.c`：

- `SYSTEM_PERIP_CLK_EN0_REG` / `SYSTEM_PERIP_RST_EN0_REG`：打开时钟、释放复位。
- `GPIO_FUNC*_OUT_SEL_CFG_REG`：这个 GPIO 输出什么信号。
- `GPIO_FUNC*_IN_SEL_CFG_REG`：这个外设信号从哪个 GPIO 读回。
- `I2C_CTR_REG`：master 模式、START、FSM reset、配置更新。
- `I2C_COMDx_REG`：START / WRITE / READ / STOP / END 微指令。
- `I2C_DATA_REG`：TX/RX FIFO 数据口。
- `I2C_INT_RAW_REG`：判断 NACK、TRANS_COMPLETE、SCL timeout。

### Lab 02 的理解标准

1. 为什么 `TXFIFO_WM` 置位不代表从机 ACK？
2. 为什么空闲总线上的扫描常用 RESTART 而不是 STOP 后 START？
3. 为什么 `END` 命令不能省？
4. GPIO Matrix 的 `OUT_SEL` 和 `IN_SEL` 分别配置什么？
5. 如何把一次“读寄存器”展开成 `START-W-REG-RESTART-R-READ-STOP-END`？

## 7. 后续实验该怎么读手册

### Lab 03：I2C 读 ES8311 ID

- 不需要再读大量 TRM；核心是复用 Lab 02 的命令序列。
- 重点补 `READ` 命令、RX FIFO 读取、repeated START。
- ES8311 的地址和 ID 寄存器来自 ES8311 datasheet，不是 ESP32-S3 TRM。

### Lab 04：I2S 输出 sine

按 PDF 983–1003 页：

1. 983–984：术语和整体架构。
2. 986–988：TDM/Philips/PCM/PDM 协议。
3. 989–991：MCLK、BCLK、TX/RX 时钟与复位。
4. 992–1000：数据格式、通道模式、发送流程。
5. 1002–1003：寄存器列表和详解。

目标值：

```text
Fs      = 48000 Hz
MCLK    = 12.288 MHz
BCLK    = 1.536 MHz
LRCK/WS = 48 kHz
format  = I2S Philips, 16-bit stereo
```

### Lab 07：中断与 DMA

先读 PDF 515–540（Interrupt Matrix），再读 345–381（GDMA），最后回到具体外设的“中断/DMA配置”小节。

理解顺序：

```text
外设产生中断源
    ↓
Interrupt Matrix 选择 CPU0/CPU1 和中断号
    ↓
CPU ISR
    ↓
读 INT_ST 判断原因
    ↓
写 INT_CLR 清标志
    ↓
通知任务层处理数据
```

GDMA 部分重点看：

- 链表描述符结构；
- TX/RX 通道配置流程；
- `inlink` / `outlink`；
- `in_suc_eof` / `out_done` 一类完成标志；
- 内部 RAM 与外部 RAM 访问限制。

## 8. 推荐学习节奏

### 第一阶段：建立闭环（1–2 周）

- 精读本文第 1–4 节。
- 完成 Lab 00/01/02。
- 每个实验都写“寄存器表 → 代码映射 → 实测结果”三列表。
- 用逻辑分析仪看 UART TX 和 I2C SCL/SDA。

### 第二阶段：扩展外设（2–4 周）

- 按 Lab 03→04→05→06 推进音频链路。
- 学会区分 SoC 外设寄存器与外部 codec 寄存器。
- 学习 I2S 时钟树和 GDMA 描述符。

### 第三阶段：从轮询到产品级驱动（持续）

- 中断矩阵、GDMA、临界区、ringbuffer。
- 错误状态、超时恢复、总线锁死处理。
- 对照 ESP-IDF 的 `soc/`、`hal/`、`driver/` 三层实现。
- 阅读 Errata，处理手册正文没写的硬件问题。

## 9. 阅读检查清单

每次结束一章，确认自己能回答：

- 这个外设的基地址在哪里？
- 数据寄存器、状态寄存器、控制寄存器分别是谁？
- 关键位的复位值和访问类型是什么？
- 时钟来自哪里？复位如何释放？
- 信号走固定 IO MUX 还是 GPIO Matrix？
- 什么时候置位启动？什么时候读状态？
- 完成标志怎么清？错误标志有哪些？
- 是否支持 GDMA？描述符放在哪里？
- 代码里的每一行 MMIO，能否指回手册的一行位域描述？
- 实测寄存器值和波形是否一致？

## 10. 一句话方法

不要把 TRM 当小说读。把它当**硬件 API 的二进制接口定义**：先确定你要观察到的硬件行为，再反查寄存器、位域、访问类型、时序和验证方法。能解释每一行寄存器操作，并有仪表结果佐证，才算真正看懂。
