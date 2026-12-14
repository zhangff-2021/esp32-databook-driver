# Korvo-2 Databook 寄存器级实验工程

这个工程用于学习“基于硬件 databook 的驱动开发”，不是学习某个 SDK 外设 API。

## 方案边界

- 不调用 ESP-IDF 外设驱动 API：
  - 不用 `driver/i2c_master.h`
  - 不用 `driver/i2s_std.h`
  - 不用 `driver/gpio.h`
  - 不用 ESP-ADF codec API
- 只用寄存器访问、位操作、寄存器 dump、示波器验证。
- IDF 只用于：
  - 编译
  - 烧录
  - 串口 monitor

## 目录结构

```text
korvo2_databook_lab/
├── CMakeLists.txt
├── main/
│   ├── CMakeLists.txt
│   └── main.c
├── README.md
└── LABS.md
```

## 编译和烧录

设置目标芯片：

```powershell
idf.py set-target esp32s3
```

编译：

```powershell
idf.py build
```

烧录并查看 log，假设串口是 `COM12`：

```powershell
idf.py -p COM12 flash monitor
```

退出 monitor：

```text
Ctrl + ]
```

如果自动下载失败：

1. 按住 BOOT。
2. 按一下 RESET。
3. 松开 RESET。
4. 松开 BOOT。
5. 重新执行烧录命令。

## 当前状态

当前工程只是骨架，`main.c` 不访问任何外设寄存器，只打印实验计划和板级信号。

下一步进入 `LABS.md` 中的 Lab 01：UART 寄存器级 TX/RX。
