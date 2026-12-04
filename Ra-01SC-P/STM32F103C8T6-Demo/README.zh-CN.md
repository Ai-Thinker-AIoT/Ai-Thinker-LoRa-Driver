# Ra-01SC-P（LLCC68 + 外置 PA，410 ~ 525 MHz）on STM32F103C8T6 —— 收发示例

[![English](https://img.shields.io/badge/English-README-green)](README.md)

安信可官网 Ra-01SC-P 页面提供的 `LLCC68_Ra-01SC-P_Ra-01SCH-P_Driver_V0.0.4.zip`（同一份包覆盖 Ra-01SC-P 与 Ra-01SCH-P；与标准包 `LLCC68_Ra-01SC_Ra-01SCH_Driver_V0.0.4.zip` **不能混用**）。单工程 + 宏切换持续发送 / 循环接收。

- 模组：Ra-01SC-P（LLCC68 + 外置 PA 与 LNA，410 ~ 525 MHz，大功率）
- MCU：STM32F103C8T6，HSE 8 MHz → 72 MHz
- 工程：`MDKProject/LLCC68STM32F103C8Demo.uvprojx`，Target `LLCC68STM32F103C8Demo`，Device `STM32F103C8`
- 串口：USART1 PA9/PA10，115200-8-N-1
- 默认射频：470.5 MHz，芯片侧 **+3 dBm（-9 ~ +3）**，BW 125 kHz，SF9，CR 4/5

---

## 1. -P 包与标准包的差别

逐文件比对（76 个文件相同），只有两处不同：

| 文件 | 差别 |
|------|------|
| `HAL/project_config.h` | `LORA_TX_OUTPUT_POWER` 22 → **3**（注释：PA 发射功率 -9 ~ 3 dBm） |
| `peripherals/radio/llcc68/radio.c` | `SetTxConfig` 开头加了 `if(power > 3) power = 3;` 钳位 |

也就是说：**-P 版不是把芯片开到 22 dBm，而是把芯片输出压到 +3 dBm 送进模组外置 PA**，由 PA 放大；软件里还有一道 ≤3 dBm 的硬钳位。

即：芯片输出压到 +3 dBm 送进模组外置 PA，由 PA 放大；不是把芯片开到 22 dBm。

## 2. 目录结构

```
STM32F103C8T6-Demo/
├── USER/                       # main.c
├── HAL/                        # project_config.h、LLCC68 board、HAL_SPI/UART、delay
├── peripherals/radio/
│   ├── llcc68/                 # llcc68.c/.h + radio.c/.h
│   └── llcc68_example/{llcc68_send, llcc68_recive}
├── STM32F10x_FWLib/ CORE/
└── MDKProject/
```

> 原厂说明书已归到仓库级 [`Docs/LLCC68-STM32F103-Demo-Manual.pdf`](../../Docs/LLCC68-STM32F103-Demo-Manual.pdf)，Ra-01SC / Ra-01SCH 两份包内是同一个文件。

## 3. 引脚与默认参数

| 信号 | STM32F103C8T6 |
|------|---------------|
| NSS / SCK / MISO / MOSI | PA4 / PA5 / PA6 / PA7 |
| nRESET | PB14 |
| BUSY | PA0 |
| DIO1 | PB1（上升沿中断） |
| LED | PA8 |
| USART1 TX / RX | PA9 / PA10，115200-8-N-1 |

`project_config.h` 另定义 `RADIO_DIO0_TXEN`（PB10）、`RADIO_DIO2`（PB8）、`RADIO_DIO3`（PB9）、`RADIO_DIO5_RXEN`（PA1），但 `SX126xIoInit()`/`LLCC68IoInit()` 把它们都设成浮空输入，代码里不驱动——-P 模组的收发切换由模组内部完成。

| 宏 | 值 | 说明 |
|----|-----|------|
| `LORA_FRE` | 470500000 | 收发频率 |
| `LORA_TX_OUTPUT_POWER` | 3 | **芯片侧功率**（-9 ~ 3），别往上加 |
| `LORA_BANDWIDTH` | 0（125 kHz） | 0/1/2 |
| `LORA_SPREADING_FACTOR` | 9 | LLCC68 上限 SF11 |
| `LORA_CODINGRATE` | 1（4/5） | 1~4 |
| `LORA_PREAMBLE_LENGTH` | 8 | 符号 |
| `LORA_RX_TIMEOUT_VALUE` | 5000 | ms |
| `LORA_DATA_SEND_OR_RECEIV_MODE` | 0 | 0 = 接收，1 = 发送 |

## 4. 运行方式

`1` 持续发送（40 字节 `"1111…"`）；`0` 循环接收（`Radio.Rx(5000 ms)`，打印 `size/rssi/snr` 与载荷）。两个 demo 都是死循环，一次一个。

## 5. 编译与烧录

Keil 打开 `MDKProject/LLCC68STM32F103C8Demo.uvprojx`，Device `STM32F103C8`，宏 `STM32F10X_MD, USE_STDPERIPH_DRIVER`，Rebuild 后 ST-LINK 下载。

> AC5 工程，本机只有 AC6，**未重新编译**；`main.c`、`llcc68.c`、`radio.c` 语法检查 exit=0。正式 HEX 请本地 Keil Rebuild。

## 6. 与原厂包的差异

- 目录收成 `STM32F103C8T6-Demo/`，源码未改；清 J-Link 日志与 `JLinkSettings.ini`；doc PDF 已归入 `Docs/LLCC68-STM32F103-Demo-Manual.pdf`。
- 868 MHz 版本见 [`../Ra-01SCH-P/STM32F103C8T6-Demo/`](../Ra-01SCH-P/STM32F103C8T6-Demo/README.zh-CN.md)。

## 7. 注意

- **先接天线再发射**，-P 的 PA 空载极易损坏。
- 供电按大功率峰值留余量（电流与功率以规格书为准，本仓库不臆造 dBm 数值）。
- **不要把标准包的 22 dBm 配置套过来**；`SetTxConfig` 里的 ≤3 dBm 钳位就是护 PA 的，删掉会直接顶死外置放大级。
- 470~510 MHz 国内有功率与占空比要求，大功率设备更要按法规降额。
- LLCC68 与 SX126x 驱动不通用；`recive` 是原厂目录拼写，不要改名。
