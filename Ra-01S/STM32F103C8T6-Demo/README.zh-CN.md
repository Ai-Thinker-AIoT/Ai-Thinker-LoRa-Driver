# Ra-01S（SX126x，410 ~ 525 MHz）on STM32F103C8T6 —— 收发示例

[![English](https://img.shields.io/badge/English-README-green)](README.md)

安信可官方 `sx126x_Ra-01S_Ra-01SH_Driver_V0.0.4` 包里的 STM32F103C8T6 demo：一套代码里带"定时发送"和"循环接收"两个示例（用宏切换），串口打印配置与收发结果，LED 闪一下提示。

- 模组：Ra-01S（SX126x，410 ~ 525 MHz，+22 dBm）
- MCU：STM32F103C8T6，HSE 8 MHz → 72 MHz
- 工程：Keil MDK，`MDKProject/SX126xSTM32F103C8Demo.uvprojx`，Target `SX126xSTM32F103C8Demo`，Device `STM32F103C8`
- 串口：USART1 = PA9 (TX) / PA10 (RX)，115200-8-N-1
- 默认射频：470.5 MHz，+22 dBm，BW 125 kHz，SF9，CR 4/5

---

## 1. 目录结构

```
STM32F103C8T6-Demo/
├── USER/                      # main.c（只做初始化 + 按宏进 send/recv demo）
├── HAL/
│   ├── project_config.h       # 全部可调参数与引脚都在这里（改频点只改这个文件）
│   ├── SX126xSTM32F103-board.c/.h  # SPI1、NSS、nRESET、BUSY、DIO1、LED 的板级实现
│   └── HAL_uart.c / delay/
├── peripherals/radio/
│   ├── radio.c / radio.h      # Semtech LoRaMac-node 移植的 Radio 抽象层
│   ├── sx126x.c / sx126x.h    # SX126x 驱动（SetRfFrequency、CalibrateImage、PA 配置等）
│   └── sx126x_example/
│       ├── sx126x_send/       # ExampleSX126xSendDemo()
│       └── sx126x_recive/     # ExampleSX126xReciveDemo()（原厂拼写就是 recive）
├── STM32F10x_FWLib/ CORE/
└── MDKProject/                # SX126xSTM32F103C8Demo.uvprojx
```

> 原厂说明书已归到仓库级 [`Docs/SX126x-STM32F103-Demo-Manual.pdf`](../../Docs/SX126x-STM32F103-Demo-Manual.pdf)，Ra-01S / Ra-01SH 两份包内是同一个文件。

## 2. 引脚（以 `HAL/project_config.h` 为准）

| 信号 | STM32F103C8T6 | 说明 |
|------|---------------|------|
| NSS (CS) | PA4 | 软件片选 |
| SCK / MISO / MOSI | PA5 / PA6 / PA7 | SPI1 |
| nRESET | PB14 | 低有效 |
| BUSY | PA0 | SX126x 的 BUSY，驱动每次发命令前轮询 |
| DIO1 | PB1 | 收发完成 / 超时中断 |
| LED | PA8 | 绿色指示灯，收发完成闪 100 ms |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

> `USER/main.c` 顶部注释写的 "RESET_PIN PB1 / DIO1_PIN PB11 / BUSY PA0" 是旧版接线，**实际代码用的是 `project_config.h` 里的 PB14 / PB1 / PA0**，接线按上表。

## 3. 默认射频参数（`HAL/project_config.h`）

| 宏 | 值 | 说明 |
|----|-----|------|
| `LORA_FRE` | 470500000（470.5 MHz） | 收发频率 |
| `LORA_TX_OUTPUT_POWER` | 22 | SX126x 芯片上限 0~22 dBm（SX127x 是 2~20） |
| `LORA_BANDWIDTH` | 0（125 kHz） | 0/1/2 = 125/250/500 kHz |
| `LORA_SPREADING_FACTOR` | 9 | 7~12 |
| `LORA_CODINGRATE` | 1（4/5） | 1~4 |
| `LORA_PREAMBLE_LENGTH` | 8 | 符号 |
| `LORA_RX_TIMEOUT_VALUE` | 5000 | ms |
| `LORA_DATA_SEND_OR_RECEIV_MODE` | 0 | **0 = 接收，1 = 发送** |

## 4. 运行方式

- `LORA_DATA_SEND_OR_RECEIV_MODE 1`：`ExampleSX126xSendDemo()`，先打一帧 40 字节 `"1111…"`，之后每 `TxDone` 立刻重发（中间只有 LED 100 ms 闪烁），等于持续发射同一串数据。
- `LORA_DATA_SEND_OR_RECEIV_MODE 0`：`ExampleSX126xReciveDemo()`，进 `Radio.Rx(5000 ms)`；收到打印 `size / rssi / snr / payload`，超时或出错自动重进接收。
- 两个 demo 都是死循环，**不会返回 main 里的 while(1)**，所以一次只能开一个。
- 串口先会打印 `SysInit OK,version:...`、`read OCP register value:0x...`、频率/功率/带宽/SF/CR/前导码等配置，便于核对。

## 5. 编译与烧录

1. Keil 打开 `MDKProject/SX126xSTM32F103C8Demo.uvprojx`，Target `SX126xSTM32F103C8Demo`，Device `STM32F103C8`。
2. 预处理宏 `STM32F10X_MD, USE_STDPERIPH_DRIVER`；OutputName `SX126xSTM32F103C8Demo`，HEX 已勾选。
3. Rebuild → ST-LINK 下载（3V3 / SWDIO / SWCLK / GND）。
4. 串口 115200 打开确认初始化与参数打印。

> 原工程是 ARM Compiler 5（AC5）工程（`pCCUsed V5.06`）。本机只装了 AC6，这次**没有重新编译**，只对全部源文件做了 arm-none-eabi-gcc `-fsyntax-only` 检查（含 `radio.c`、`sx126x.c`、两个 example，全部通过）。正式 HEX 请在本地 Keil Rebuild。

## 6. 与原厂包的差异

- 外层 `sx126x_Ra-01S_Ra-01SH_Driver_V0.0.4/` 收成 `STM32F103C8T6-Demo/`，源码未改动。
- 清掉 J-Link 日志与 `JLinkSettings.ini`；原厂 doc 里的中文 PDF 名是 GBK，已归入 `Docs/SX126x-STM32F103-Demo-Manual.pdf`（内容不变）。
- 这份包同时覆盖 Ra-01S 与 Ra-01SH，868 MHz 版本见 [`../Ra-01SH/STM32F103C8T6-Demo/`](../../Ra-01SH/STM32F103C8T6-Demo/README.zh-CN.md)。

## 7. 注意

- **先接天线再发射**；+22 dBm 空载会损伤 PA。
- SX126x 与 SX127x 的 PA 口径不同：SX126x 可到 +22 dBm，寄存器命令集与 SX127x 完全不同，两套驱动不能互换。
- `SX126xCalibrateImage()` 会按频点自动选校准区间（470.5 MHz 走 `0x75/0x81`），改频点后不用手动改这个函数。
- BUSY 是 SX126x 特有的握手脚，漏接会表现为"命令全发出去但模块不动"，接线务必接上 PA0。
- 470.5 MHz 属国内 470~510 MHz 微功率频段，默认 22 dBm 仅实验室用，产品需按法规降功率。
- 原厂把接收示例目录拼成 `recive`（不是 receive），改名会破坏工程引用，保持原样。
