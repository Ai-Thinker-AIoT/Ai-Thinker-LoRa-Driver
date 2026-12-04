# Ra-01SC（LLCC68，410 ~ 525 MHz）on STM32F103C8T6 —— 收发示例

[![English](https://img.shields.io/badge/English-README-green)](README.md)

安信可官网 Ra-01SC 页面提供的 `LLCC68_Ra-01SC_Ra-01SCH_Driver_V0.0.4.zip`（同一份包覆盖 Ra-01SC 与 Ra-01SCH）。单工程 + 宏切换：`LORA_DATA_SEND_OR_RECEIV_MODE` 选持续发送或循环接收，串口打印配置与收发结果。

- 模组：Ra-01SC（LLCC68，410 ~ 525 MHz，+22 dBm）
- MCU：STM32F103C8T6，HSE 8 MHz → 72 MHz
- 工程：`MDKProject/LLCC68STM32F103C8Demo.uvprojx`，Target `LLCC68STM32F103C8Demo`，Device `STM32F103C8`
- 串口：USART1 PA9/PA10，115200-8-N-1
- 默认射频：470.5 MHz，+22 dBm，BW 125 kHz，SF9，CR 4/5

---

## 1. 目录结构

```
STM32F103C8T6-Demo/
├── USER/                       # main.c：初始化 + 按宏进 llcc68 的 send / recive demo
├── HAL/
│   ├── project_config.h        # 频点/功率/带宽/SF/引脚全在这里
│   ├── LLCC68STM32F103-board.c/.h  # SPI1、NSS、nRESET、BUSY、DIO1、LED
│   ├── HAL_SPI.c / HAL_uart.c / delay.c
├── peripherals/radio/
│   ├── llcc68/                 # llcc68.c/.h（LLCC68 命令集驱动）+ radio.c/.h（Radio 抽象层）
│   └── llcc68_example/
│       ├── llcc68_send/        # ExampleLLCC68SendDemo()
│       └── llcc68_recive/      # ExampleLLCC68ReciveDemo()（原厂拼写就是 recive）
├── STM32F10x_FWLib/ CORE/
└── MDKProject/
```

> 原厂说明书已归到仓库级 [`Docs/LLCC68-STM32F103-Demo-Manual.pdf`](../../Docs/LLCC68-STM32F103-Demo-Manual.pdf)，Ra-01SC / Ra-01SCH 两份包内是同一个文件。

## 2. 引脚（以 `HAL/project_config.h` 为准）

| 信号 | STM32F103C8T6 | 说明 |
|------|---------------|------|
| NSS / SCK / MISO / MOSI | PA4 / PA5 / PA6 / PA7 | SPI1，软件片选 |
| nRESET | PB14 | 低有效 |
| BUSY | PA0 | 每条命令前等它拉低 |
| DIO1 | PB1 | 收发完成 / 超时中断 |
| LED | PA8 | 事件提示 |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

`USER/main.c` 顶部注释的 "RESET PB1 / DIO1 PB11" 是旧接线说明，**以 `project_config.h` 为准**。

## 3. 默认射频参数

| 宏 | 值 | 说明 |
|----|-----|------|
| `LORA_FRE` | 470500000（470.5 MHz） | 收发频率 |
| `LORA_TX_OUTPUT_POWER` | 22 | LLCC68 上限 0~22 dBm（注释沿用 SX126x 的说明） |
| `LORA_BANDWIDTH` | 0（125 kHz） | 0/1/2 = 125/250/500 kHz |
| `LORA_SPREADING_FACTOR` | 9 | **LLCC68 规格书只到 SF11**，`7~12` 注释是从 SX126x 抄来的 |
| `LORA_CODINGRATE` | 1（4/5） | 1~4 |
| `LORA_PREAMBLE_LENGTH` | 8 | 符号 |
| `LORA_RX_TIMEOUT_VALUE` | 5000 | ms |
| `LORA_DATA_SEND_OR_RECEIV_MODE` | 0 | 0 = 接收，1 = 发送 |

## 4. 运行方式

`1` → `ExampleLLCC68SendDemo()`：先发 40 字节 `"1111…"`，之后每 `TxDone` 立即重发（间隔只有 LED 闪 100 ms），等于持续发射。
`0` → `ExampleLLCC68ReciveDemo()`：`Radio.Rx(5000 ms)`，收到打印 `size/rssi/snr/payload`，超时或出错自动重进接收。
两个 demo 都是死循环，一次只能开一个；串口先打印版本、OCP 寄存器值与射频参数。

## 5. 编译与烧录

Keil 打开 `MDKProject/LLCC68STM32F103C8Demo.uvprojx`，Device `STM32F103C8`，宏 `STM32F10X_MD, USE_STDPERIPH_DRIVER`，HEX 已勾选，Rebuild 后 ST-LINK 下载，串口 115200 核对。

> AC5 工程（`pCCUsed V5.06`），本机只有 AC6，**未重新编译**；`main.c`、`llcc68.c`、`radio.c` 的 `arm-none-eabi-gcc -fsyntax-only` 均 exit=0。正式 HEX 请本地 Keil Rebuild。

## 6. 与原厂包的差异

- 外层 `LLCC68_Ra-01SC_Ra-01SCH_Driver_V0.0.4/` 收成 `STM32F103C8T6-Demo/`，源码未改。
- 清掉 J-Link 日志 / `JLinkSettings.ini`；GBK 乱码的 doc PDF 已归入 `Docs/LLCC68-STM32F103-Demo-Manual.pdf`（内容不变）。
- 868 MHz 版本见 [`../Ra-01SCH/STM32F103C8T6-Demo/`](../Ra-01SCH/STM32F103C8T6-Demo/README.zh-CN.md)。

## 7. 注意

- **先接天线再发射**；+22 dBm 空载会损伤输出级。
- LLCC68 与 SX126x 命令集接近但不完全等价（功率上限、SF 范围、可选频段不同），**两套驱动不能互换**，`llcc68.c` 里的函数名与结构都是独立的。
- 470~510 MHz 属国内微功率频段，22 dBm 只适合实验室，产品要按法规降功率。
- 原厂把接收示例目录拼成 `recive`，改名会破坏工程引用，保持原样。
