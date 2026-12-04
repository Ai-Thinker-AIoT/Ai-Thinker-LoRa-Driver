# Ra-01S-P（SX126x + 外置 PA，410 ~ 525 MHz）on STM32F103C8T6 —— 收发示例

[![English](https://img.shields.io/badge/English-README-green)](README.md)

安信可官网 Ra-01S-P 页面提供的 `sx126x_Ra-01S-P_Ra-01SH-P_Driver_V0.0.4.zip`（标准版包是 `sx126x_Ra-01S_Ra-01SH_Driver_V0.0.4.zip`，两者**不能混用**：-P 包的发射功率口径不同）。同样是"宏切换持续发送 / 循环接收"的单工程。

- 模组：Ra-01S-P（SX126x + 外置 PA + LNA，410 ~ 525 MHz，标称 +29 dBm）
- MCU：STM32F103C8T6，HSE 8 MHz → 72 MHz
- 工程：`MDKProject/SX126xSTM32F103C8Demo.uvprojx`，Target `SX126xSTM32F103C8Demo`，Device `STM32F103C8`
- 串口：USART1 PA9/PA10，115200-8-N-1
- 默认射频：470.5 MHz，芯片侧 **+3 dBm（-9 ~ +3 dBm 区间）**，BW 125 kHz，SF9，CR 4/5

---

## 1. -P 包和标准包的实际差别

逐文件比对（76 个文件相同），只有两处不同：

| 文件 | 差别 |
|------|------|
| `HAL/project_config.h` | `LORA_TX_OUTPUT_POWER` 22 → **3**（注释：PA 发射功率 -9 ~ 3 dBm） |
| `peripherals/radio/sx126x/radio.c` | `SetTxPower` 里加了 `if(power > 3) power = 3;` 的钳位 |

也就是说：**-P 版并不是把芯片功率开到 22 dBm，而是把 SX126x 的输出压低到 +3 dBm 送进模组的外置 PA，由 PA 放大到 +29 dBm**。把标准版的 22 dBm 配置搬到 -P 上会烧 PA 前端，这一点一定要注意。

## 2. 目录结构

```
STM32F103C8T6-Demo/
├── USER/                      # main.c：初始化 + 按宏进 send/recv
├── HAL/
│   ├── project_config.h       # 参数与引脚
│   ├── SX126xSTM32F103-board.c/.h
│   └── HAL_uart.c / delay/
├── peripherals/radio/
│   ├── radio.c / radio.h      # -P 版在此处钳位功率 ≤ 3 dBm
│   ├── sx126x.c / sx126x.h
│   └── sx126x_example/{sx126x_send, sx126x_recive}
├── STM32F10x_FWLib/ CORE/
└── MDKProject/
```

> 原厂说明书已归到仓库级 [`Docs/SX126x-STM32F103-Demo-Manual.pdf`](../../Docs/SX126x-STM32F103-Demo-Manual.pdf)，Ra-01S / Ra-01SH 两份包内是同一个文件。

## 3. 引脚（以 `HAL/project_config.h` 为准）

| 信号 | STM32F103C8T6 | 说明 |
|------|---------------|------|
| NSS / SCK / MISO / MOSI | PA4 / PA5 / PA6 / PA7 | SPI1，软件片选 |
| nRESET | PB14 | 低有效 |
| BUSY | PA0 | 每条命令前必须等它拉低 |
| DIO1 | PB1 | 收发完成 / 超时中断（上升沿） |
| LED | PA8 | 事件提示 |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

`USER/main.c` 顶部注释的 "RESET PB1 / DIO1 PB11" 是旧接线，以 `project_config.h` 为准。

`project_config.h` 里另外定义了 `RADIO_DIO0_TXEN`（PB10）、`RADIO_DIO2`（PB8）、`RADIO_DIO3`（PB9）、`RADIO_DIO5_RXEN`（PA1），但 `SX126xIoInit()` 把这几个脚都设成**浮空输入**，代码里没有驱动它们——-P 模组的 PA 收发切换由模组内部完成（`radio.c` 里 `SX126xSetDio2AsRfSwitchCtrl(true)` 打开 DIO2 作 RF 开关），主机不需要手动拉 TXEN/RXEN。

## 4. 默认射频参数

| 宏 | 值 | 说明 |
|----|-----|------|
| `LORA_FRE` | 470500000（470.5 MHz） | 收发频率 |
| `LORA_TX_OUTPUT_POWER` | 3 | **芯片侧功率**，-P 的口径是 -9 ~ 3 |
| `LORA_BANDWIDTH` | 0（125 kHz） | 0/1/2 = 125/250/500 kHz |
| `LORA_SPREADING_FACTOR` | 9 | 7~12 |
| `LORA_CODINGRATE` | 1（4/5） | 1~4 |
| `LORA_PREAMBLE_LENGTH` | 8 | 符号 |
| `LORA_RX_TIMEOUT_VALUE` | 5000 | ms |
| `LORA_DATA_SEND_OR_RECEIV_MODE` | 0 | 0 = 接收，1 = 发送 |

## 5. 运行方式

`1` → `ExampleSX126xSendDemo()`：首发 40 字节 `"1111…"`，之后每 `TxDone` 立即重发，间隔只有 LED 闪 100 ms。
`0` → `ExampleSX126xReciveDemo()`：`Radio.Rx(5000 ms)`，收到打印 `size/rssi/snr/payload`，超时或出错自动重进接收。
两个 demo 都是死循环，一次只能开一个；串口先打印版本、OCP 寄存器值与频率/功率/带宽/SF/CR/前导码。

## 6. 编译与烧录

Keil 打开 `MDKProject/SX126xSTM32F103C8Demo.uvprojx`，Device `STM32F103C8`，宏 `STM32F10X_MD, USE_STDPERIPH_DRIVER`，HEX 已勾选，Rebuild 后 ST-LINK 下载，串口 115200 核对打印。

> 原工程是 AC5（`pCCUsed V5.06`）工程，本机只有 AC6，**未重新编译**；已用 arm-none-eabi-gcc `-fsyntax-only` 检查 `main.c`、`radio.c`、`sx126x.c`（exit=0）。正式 HEX 请本地 Keil Rebuild。

## 7. 注意

- **先接天线再发射**，-P 版的 PA 更怕失配和开路，空载发射极易烧输出级。
- 供电按 -P 的规格留余量（发射电流约 700 mA 量级，具体以规格书为准），3.3 V 线径、去耦和 LDO 能力都要按峰值算。
- **不要**把标准版 `sx126x_Ra-01S_Ra-01SH_Driver` 的 22 dBm 配置套到本模组；本包在 `radio.c` 里做了 ≤3 dBm 的硬钳位，删掉会直接打坏 PA。
- 470~510 MHz 国内有明确的功率/占空比要求，+29 dBm 输出必须按法规与场景降额，这里不做功率换算，以规格书为准。
- 本工程只适用 Ra-01S-P；Ra-01SH-P 的 868 版本见 [`../../Ra-01SH-P/STM32F103C8T6-Demo/`](../../Ra-01SH-P/STM32F103C8T6-Demo/README.zh-CN.md)。
