# Lab02 I2C Databook 寄存器实验表

本表对应 `components/databook_i2c/databook_i2c.c` 中当前寄存器级 I2C scanner。

说明：

- `offset` 是相对对应基址的偏移。
- `reset` 是 TRM 中给出的复位值或复位位含义；写触发类寄存器没有常规保持值。
- `代码值` 是当前 SDK 写入、读回或用于编码的值。
- 对于 read-modify-write 寄存器，表中写的是当前代码实际配置的 bit/字段，不一定是整个寄存器固定值。
- I2C0 基址来自 SOC header，当前运行 log 验证为 `0x60013000`。

## 1. 基址与系统时钟/复位

| 宏名 | 手册章节 | 寄存器名 | offset | bit | reset | 代码值 | 作用 |
|---|---|---|---:|---|---|---|---|
| `I2C0_BASE` | TRM 4.3.5.1 表 4.3-3（手册页 391） | TRM 表项：`I2C 控制器 0`；IDF 头文件宏：`DR_REG_I2C_EXT_BASE` | — | — | — | `0x60013000` | I2C0 寄存器基址 |
| `GPIO_BASE` | TRM 6.14 / 6.15 | `DR_REG_GPIO_BASE` | — | — | — | SOC header | GPIO 寄存器基址 |
| `IO_MUX_BASE` | TRM 6.14 / 6.15 | `DR_REG_IO_MUX_BASE` | — | — | — | SOC header | IO_MUX 寄存器基址 |
| `SYSTEM_BASE` | TRM 17.4 / 17.6 | `DR_REG_SYSTEM_BASE` | — | — | — | SOC header | SYSTEM 寄存器基址 |
| `SYSTEM_PERIP_CLK_EN0_REG0` | TRM 17.5 / Register 17.4 | `SYSTEM_PERIP_CLK_EN0_REG` | `0x18` | — | `0x00000000` | read-modify-write | 外设时钟使能寄存器 |
| `SYSTEM_PERIP_RST_EN0_REG0` | TRM 17.5 / Register 17.6 | `SYSTEM_PERIP_RST_EN0_REG` | `0x20` | — | `0x00000000` | read-modify-write | 外设复位控制寄存器 |
| `I2C_EXT0_CLK_EN` | TRM 17.5 / Register 17.4、17.6 | `SYSTEM_I2C_EXT0_CLK_EN` / `SYSTEM_I2C_EXT0_RST` | — | `bit7` | `0` | `1` | I2C0 时钟使能；复位寄存器中也使用 bit7 控制 I2C_EXT0 复位 |

时钟/复位流程：

```text
SYSTEM_PERIP_CLK_EN0[7] = 1   开 I2C0 时钟
SYSTEM_PERIP_RST_EN0[7]  = 1   I2C0 进入复位
SYSTEM_PERIP_RST_EN0[7]  = 0   I2C0 退出复位
```

### 如何找到 `I2C0_BASE`

不要在第 27.7 节找基址。第 27.7 节只给 I2C 寄存器相对偏移，例如 `I2C_CTR_REG` 是 `0x0004`。

基址要查第 4 章：

```text
第 4 章 系统和存储器
  4.3.5 外设与存储器地址映射
    表 4.3-3 外设地址映射表
      目标：I2C 控制器 0
      低位地址：0x6001_3000
      高位地址：0x6001_3FFF
      容量：4 KB
```

表里的“低位地址”就是外设基址，所以：

```text
I2C 控制器 0 base = 0x6001_3000 = 0x60013000
```

IDF SOC 头文件把这个值定义成：

```c
#define DR_REG_I2C_EXT_BASE 0x60013000
```

代码再写成：

```c
#define I2C0_BASE (DR_REG_I2C_EXT_BASE)
```

因此表里的 `代码值 0x60013000` 来自 TRM 第 4 章地址映射表；`DR_REG_I2C_EXT_BASE` 是 IDF 头文件中的符号名，不是 TRM 第 27 章的寄存器名。

## 2. GPIO / IO_MUX 路由

| 宏名 | 手册章节 | 寄存器名 | offset | bit | reset | 代码值 | 作用 |
|---|---|---|---:|---|---|---|---|
| `GPIO_PIN17_REG0` | TRM 6.15.1 | `GPIO_PIN17_REG` | `0xB8` | `bit2 = PAD_DRIVER` | `0` | `|= 1` | GPIO17 设置开漏/PAD 驱动模式，用于 I2C SDA |
| `GPIO_PIN18_REG0` | TRM 6.15.1 | `GPIO_PIN18_REG` | `0xBC` | `bit2 = PAD_DRIVER` | `0` | `|= 1` | GPIO18 设置开漏/PAD 驱动模式，用于 I2C SCL |
| `GPIO_ENABLE_W1TS_REG0` | TRM 6.15.1 | `GPIO_ENABLE_W1TS_REG` | `0x24` | `bit17`、`bit18` | W1TS 无常规保持值 | `0x00060000` | 写 1 置位 GPIO17/18 输出使能 |
| `IO_MUX_GPIO17_REG` | TRM 6.15.2 | `IO_MUX_GPIO17_REG` | `0x48` | `[14:12] = MCU_SEL` | 随 pad 默认 | `MCU_SEL = 1` | 选择 GPIO Matrix 功能 |
| `IO_MUX_GPIO18_REG` | TRM 6.15.2 | `IO_MUX_GPIO18_REG` | `0x4C` | `[14:12] = MCU_SEL` | 随 pad 默认 | `MCU_SEL = 1` | 选择 GPIO Matrix 功能 |
| `GPIO_FUNC17_OUT_SEL_CFG_REG0` | TRM 6.15.1 | `GPIO_FUNC17_OUT_SEL_CFG_REG` | `0x598` | `[8:0] = OUT_SEL` | `0x100` | `90` | GPIO17 输出源选择为 `I2CEXT0_SDA_OUT_IDX` |
| `GPIO_FUNC18_OUT_SEL_CFG_REG0` | TRM 6.15.1 | `GPIO_FUNC18_OUT_SEL_CFG_REG` | `0x59C` | `[8:0] = OUT_SEL` | `0x100` | `89` | GPIO18 输出源选择为 `I2CEXT0_SCL_OUT_IDX` |
| `GPIO_FUNC89_IN_SEL_CFG_REG0` | TRM 6.15.1 | `GPIO_FUNC89_IN_SEL_CFG_REG` | `0x2B8` | `[5:0]=IN_SEL`，`bit7=SIG_IN_SEL` | `0` | `18 \| BIT(7)` = `0x92` | I2C0 SCL 输入信号 89 来自 GPIO18 |
| `GPIO_FUNC90_IN_SEL_CFG_REG0` | TRM 6.15.1 | `GPIO_FUNC90_IN_SEL_CFG_REG` | `0x2BC` | `[5:0]=IN_SEL`，`bit7=SIG_IN_SEL` | `0` | `17 \| BIT(7)` = `0x91` | I2C0 SDA 输入信号 90 来自 GPIO17 |

信号编号来自 `soc/gpio_sig_map.h`：

```text
I2CEXT0_SCL_IN_IDX  = 89
I2CEXT0_SCL_OUT_IDX = 89
I2CEXT0_SDA_IN_IDX  = 90
I2CEXT0_SDA_OUT_IDX = 90
```

## 3. I2C 寄存器地址宏

| 宏名 | 手册章节 | 寄存器名 | offset | bit | reset | 代码值 | 作用 |
|---|---|---|---:|---|---|---|---|
| `I2C_SCL_LOW_PERIOD_REG0` | TRM 27.8 / Register 27.1 | `I2C_SCL_LOW_PERIOD_REG` | `0x00` | `[8:0]` | `0` | `127` | 配置 SCL 低电平周期 |
| `I2C_CTR_REG0` | TRM 27.8 / Register 27.11 | `I2C_CTR_REG` | `0x04` | 多 bit | `0x00000003` | `0x00000013` | I2C 控制寄存器 |
| `I2C_SR_REG0` | TRM 27.8 / Register 27.19 | `I2C_SR_REG` | `0x08` | 多 bit | `0x0000C000` | 只读 | I2C 状态寄存器，当前仅 dump |
| `I2C_TO_REG0` | TRM 27.8 / Register 27.12 | `I2C_TO_REG` | `0x0C` | `bit5=EN`，`[4:0]=VALUE` | `0x10` | `16 \| BIT(5)` = `0x30` | 总线 timeout 控制 |
| `I2C_FIFO_CONF_REG0` | TRM 27.8 / Register 27.14 | `I2C_FIFO_CONF_REG` | `0x18` | `bit12/13/14` | `0x408B` | `0x0000408B` | FIFO 复位和 FIFO 指针控制 |
| `I2C_DATA_REG0` | TRM 27.8 / Register 27.21 | `I2C_DATA_REG` | `0x1C` | `[7:0]` | `0` | `addr_write` | 通过 FIFO 写入要发送的字节 |
| `I2C_INT_RAW_REG0` | TRM 27.8 / Register 27.22 | `I2C_INT_RAW_REG` | `0x20` | 多 bit | `0x00000002` | 只读 | 轮询 NACK / TRANS_COMPLETE / timeout |
| `I2C_INT_CLR_REG0` | TRM 27.8 / Register 27.23 | `I2C_INT_CLR_REG` | `0x24` | WT | `0` | `0xFFFFF` 或具体 mask | 写 1 清 raw interrupt |
| `I2C_SDA_HOLD_REG0` | TRM 27.8 / Register 27.2 | `I2C_SDA_HOLD_REG` | `0x30` | `[8:0]` | `0` | `63` | SDA hold time |
| `I2C_SDA_SAMPLE_REG0` | TRM 27.8 / Register 27.3 | `I2C_SDA_SAMPLE_REG` | `0x34` | `[8:0]` | `0` | `127` | SDA 采样时刻 |
| `I2C_SCL_HIGH_PERIOD_REG0` | TRM 27.8 / Register 27.4 | `I2C_SCL_HIGH_PERIOD_REG` | `0x38` | `[8:0]`，`[15:9]` | `0` | `114 \| (14<<9)` = `0x1C72` | SCL 高电平和 wait-high 配置 |
| `I2C_SCL_START_HOLD_REG0` | TRM 27.8 / Register 27.5 | `I2C_SCL_START_HOLD_REG` | `0x40` | `[8:0]` | `0x08` | `127` | START 时 SDA/SCL 保持时间 |
| `I2C_SCL_RSTART_SETUP_REG0` | TRM 27.8 / Register 27.6 | `I2C_SCL_RSTART_SETUP_REG` | `0x44` | `[8:0]` | `0x08` | `127` | RESTART 建立时间 |
| `I2C_SCL_STOP_HOLD_REG0` | TRM 27.8 / Register 27.7 | `I2C_SCL_STOP_HOLD_REG` | `0x48` | `[8:0]` | `0x08` | `127` | STOP 保持时间 |
| `I2C_SCL_STOP_SETUP_REG0` | TRM 27.8 / Register 27.8 | `I2C_SCL_STOP_SETUP_REG` | `0x4C` | `[8:0]` | `0x08` | `127` | STOP 建立时间 |
| `I2C_CLK_CONF_REG0` | TRM 27.8 / Register 27.16 | `I2C_CLK_CONF_REG` | `0x54` | `bit20=SEL`，`bit21=ACTIVE` | `0x00200000` | `0x00200000` | 打开 I2C_SCLK，默认 XTAL_CLK |
| `I2C_COMD0_REG0` | TRM 27.8 / Register 27.26 | `I2C_COMD0_REG` | `0x58` | `[13:0]` | `0` | `0x3000` | RESTART 命令 |
| `I2C_COMD1_REG0` | TRM 27.8 / Register 27.27 | `I2C_COMD1_REG` | `0x5C` | `[13:0]` | `0` | `0x0901` | WRITE 1 byte + ACK check |
| `I2C_COMD2_REG0` | TRM 27.8 / Register 27.28 | `I2C_COMD2_REG` | `0x60` | `[13:0]` | `0` | `0x1000` | STOP 命令 |
| `I2C_COMD3_REG0` | TRM 27.8 / Register 27.29 | `I2C_COMD3_REG` | `0x64` | `[13:0]` | `0` | `0x2000` | END 命令 |
| `I2C_SCL_ST_TIME_OUT_REG0` | TRM 27.8 / Register 27.9 | `I2C_SCL_ST_TIME_OUT_REG` | `0x78` | `[4:0]` | `0x10` | `23` | SCL_FSM 超时阈值 |
| `I2C_SCL_MAIN_ST_TIME_OUT_REG0` | TRM 27.8 / Register 27.10 | `I2C_SCL_MAIN_ST_TIME_OUT_REG` | `0x7C` | `[4:0]` | `0x10` | `23` | SCL_MAIN_FSM 超时阈值 |
| `I2C_SCL_SP_CONF_REG0` | TRM 27.8 / Register 27.17 | `I2C_SCL_SP_CONF_REG` | `0x80` | `bit0=EN`，`[5:1]=NUM` | `0` | `BIT(0) \| (9<<1)` = `0x13` | timeout 后恢复 SCL 的辅助配置 |

## 4. I2C bit/字段宏

| 宏名 | 手册章节 | 寄存器名 | offset | bit | reset | 代码值 | 作用 |
|---|---|---|---:|---|---|---|---|
| `I2C_CTR_SDA_FORCE_OUT` | TRM 27.8 / Register 27.11 | `I2C_CTR_REG` | `0x04` | `bit0` | `1` | `1` | SDA 强制输出模式 |
| `I2C_CTR_SCL_FORCE_OUT` | TRM 27.8 / Register 27.11 | `I2C_CTR_REG` | `0x04` | `bit1` | `1` | `1` | SCL 强制输出模式 |
| `I2C_CTR_MS_MODE` | TRM 27.8 / Register 27.11 | `I2C_CTR_REG` | `0x04` | `bit4` | `0` | `1` | I2C master 模式 |
| `I2C_CTR_TRANS_START` | TRM 27.4.14 / 27.8 Register 27.11 | `I2C_CTR_REG` | `0x04` | `bit5`，WT | `0` | 写 1 触发 | 启动 TX FIFO 数据传输 |
| `I2C_CTR_FSM_RST` | TRM 27.8 / Register 27.11 | `I2C_CTR_REG` | `0x04` | `bit10`，WT | `0` | 写 1 触发 | 复位 I2C FSM |
| `I2C_CTR_CONF_UPGATE` | TRM 27.4.5 / 27.8 Register 27.11 | `I2C_CTR_REG` | `0x04` | `bit11`，WT | `0` | 写 1 触发 | 把 APB 配置同步到 I2C 内部时钟域 |
| `I2C_FIFO_RX_FIFO_RST` | TRM 27.8 / Register 27.14 | `I2C_FIFO_CONF_REG` | `0x18` | `bit12` | `0` | 脉冲写 1 | 复位 RX FIFO |
| `I2C_FIFO_TX_FIFO_RST` | TRM 27.8 / Register 27.14 | `I2C_FIFO_CONF_REG` | `0x18` | `bit13` | `0` | 脉冲写 1 | 复位 TX FIFO |
| `I2C_FIFO_PRT_EN` | TRM 27.8 / Register 27.14 | `I2C_FIFO_CONF_REG` | `0x18` | `bit14` | `1` | `1` | 打开 FIFO 指针控制 |
| `I2C_INT_TRANS_COMPLETE_RAW` | TRM 27.6 / 27.8 Register 27.22 | `I2C_INT_RAW_REG` | `0x20` | `bit7` | `0` | 读 | 传输完成；probe 中判为发现设备 |
| `I2C_INT_NACK_RAW` | TRM 27.6 / 27.8 Register 27.22 | `I2C_INT_RAW_REG` | `0x20` | `bit10` | `0` | 读 | 地址无 ACK；probe 中判为无设备 |
| `I2C_SCL_ST_TO_RAW` | TRM 27.6 / 27.8 Register 27.22 | `I2C_INT_RAW_REG` | `0x20` | `bit13` | `0` | 读 | SCL_FSM 状态超时 |
| `I2C_SCL_MAIN_ST_TO_RAW` | TRM 27.6 / 27.8 Register 27.22 | `I2C_INT_RAW_REG` | `0x20` | `bit14` | `0` | 读 | SCL_MAIN_FSM 状态超时 |
| `I2C_CTR_BASE_VALUE` | TRM 27.8 / Register 27.11 | `I2C_CTR_REG` | `0x04` | `bit0 + bit1 + bit4` | `0x3` | `0x13` | SDA/SCL force out + master mode |

## 5. 命令编码宏

命令寄存器格式见 TRM 27.4.9 和 27.8 Register 27.26~27.29。

| 宏名 | 手册章节 | 寄存器名 | offset | bit | reset | 代码值 | 作用 |
|---|---|---|---:|---|---|---|---|
| `I2C_CMD_ACK_CHECK_EN` | TRM 27.4.9 / Register 27.26 | `I2C_COMMANDx` | `0x58~0x74` | `bit8` | `0` | `0x100` | WRITE 命令检查 ACK |
| `I2C_CMD_OP_CODE_MASK` | TRM 27.4.9 / Register 27.26 | `I2C_COMMANDx` | `0x58~0x74` | opcode 值掩码 | `0` | `0x7` | 限制 opcode 取值 |
| `I2C_CMD_OP_CODE_SHIFT` | TRM 27.4.9 / Register 27.26 | `I2C_COMMANDx` | `0x58~0x74` | `[13:11]` | `0` | `11` | opcode 左移 11 位 |
| `I2C_CMD_RESTART` | TRM 27.4.9 | `I2C_COMMANDx` | `0x58~0x74` | `[13:11]` | `0` | `6` → `0x3000` | 产生 START/RESTART |
| `I2C_CMD_WRITE` | TRM 27.4.9 | `I2C_COMMANDx` | `0x58~0x74` | `[13:11]` | `0` | `1` → `0x0800` | 写 TX FIFO 中数据 |
| `I2C_CMD_STOP` | TRM 27.4.9 | `I2C_COMMANDx` | `0x58~0x74` | `[13:11]` | `0` | `2` → `0x1000` | 产生 STOP |
| `I2C_CMD_END` | TRM 27.4.9 | `I2C_COMMANDx` | `0x58~0x74` | `[13:11]` | `0` | `4` → `0x2000` | 命令序列结束 |

`i2c_cmd()` 拼出的实际命令：

| 命令 | opcode | byte_num | flags | 最终值 | 写入寄存器 |
|---|---:|---:|---:|---:|---|
| RESTART | `6` | `0` | `0` | `0x3000` | `I2C_COMD0_REG` |
| WRITE + ACK CHECK | `1` | `1` | `0x100` | `0x0901` | `I2C_COMD1_REG` |
| STOP | `2` | `0` | `0` | `0x1000` | `I2C_COMD2_REG` |
| END | `4` | `0` | `0` | `0x2000` | `I2C_COMD3_REG` |

## 6. probe 判断表

| 条件 | 对应 bit | 判断 | 代码动作 |
|---|---|---|---|
| `NACK_RAW = 1` | `INT_RAW[10]` | 该地址无设备 ACK | 清 `NACK`，返回 `0` |
| `SCL_ST_TO_RAW = 1` | `INT_RAW[13]` | SCL_FSM 超时 | 清 timeout，恢复 SCL，返回 `0` |
| `SCL_MAIN_ST_TO_RAW = 1` | `INT_RAW[14]` | SCL_MAIN_FSM 超时 | 清 timeout，恢复 SCL，返回 `0` |
| `TRANS_COMPLETE_RAW = 1` | `INT_RAW[7]` | 命令序列完成且未 NACK | 清 complete，返回 `1` |
| 2000 次轮询仍未完成 | — | probe 超时 | 打印 `INT_RAW`，返回 `0` |

## 7. 当前实验的闭环

```text
TRM 第17章：
  SYSTEM_PERIP_CLK_EN0[7] = 1
  SYSTEM_PERIP_RST_EN0[7]  = 1 -> 0

TRM 第6章：
  GPIO17/18 MCU_SEL = 1
  GPIO_FUNC17/18_OUT_SEL = 90/89
  GPIO_FUNC89/90_IN_SEL = 18/17

TRM 第27.4节：
  timing registers
  CTR = 0x13
  FIFO_CONF reset pulse

TRM 第27.5节：
  DATA_REG = addr7 << 1
  COMD0 = RESTART
  COMD1 = WRITE + ACK check
  COMD2 = STOP
  COMD3 = END
  TRANS_START = 1

TRM 第27.6节：
  INT_RAW[NACK]             -> 无设备
  INT_RAW[TRANS_COMPLETE]   -> 找到设备
  INT_RAW[SCL timeout]      -> 总线异常
```
