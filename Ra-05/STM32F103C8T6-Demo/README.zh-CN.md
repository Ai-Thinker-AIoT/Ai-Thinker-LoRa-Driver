# Ra-05（SX1281，2.4 GHz）on STM32F103C8T6 —— 收发示例

[![English](https://img.shields.io/badge/English-README-green)](README.md)

安信可官网 Ra-05 页面提供的 `sx1281_driver_1.0.zip`（Ra-05 / Ra-05U 共用同一份包）。单工程 + `SEND_MODE` 宏切换发送 / 接收，串口打印 IRQ 回调事件。

- 模组：Ra-05（SX1281，2400 ~ 2500 MHz，LoRa / FLRC，板载天线）
- MCU：STM32F103C8T6
- 工程：`Project.uvprojx`（Target `Target 1`，Device `STM32F103C8`，输出名 `Project`）
- 串口：USART1 PA9/PA10，115200-8-N-1
- 默认射频：**2426 MHz**（原厂宏名就是 `RF_BL_ADV_CHANNEL_38`，BLE 广播 38 信道中心点），13 dBm，BW 1600 kHz，SF10，CR 4/7

---

## 1. 频点说明（为什么没改 868）

SX1281 只有 **2400 ~ 2500 MHz**，没有 sub-GHz 频段，所以本工程**不做 868 派生**——868 对这颗芯片没有意义。原来"高频版改 868"的规则只适用于 SX126x / LLCC68 里同时有 800/900 MHz 版本的那几款。

## 2. 目录结构

```
STM32F103C8T6-Demo/
├── User/            # main.c（射频初始化 + 收发流程）、main.h（频点/功率/载荷长度）
├── SX1281/          # sx1281.c/.h（SX1281 命令集）、sx1281-hal.c/.h、radio.h
├── HW-SPL/          # hw.c、hw-spi.c、hw-uart.c、hw-gpio.c（SPL 板级）
├── Start/           # CMSIS core_cm3、startup_stm32f10x_md.s、stm32f10x.h
├── Library/         # STM32F10x 标准外设库全量
├── Boards/          # boards.h（引脚宏；nucleo-l476rg.h 是 STM32L4 遗留文件，未使用）
├── Project.uvprojx
└── Target 1.BAT     # 原厂构建脚本
```

## 3. 引脚（`Boards/boards.h`）

| 信号 | STM32F103C8T6 | 说明 |
|------|---------------|------|
| SCK / MISO / MOSI | PA5 / PA6 / PA7 | SPI1 |
| NSS | **PB7** | `RADIO_0_NSS`，软件片选；`RADIO_1_NSS`（PB12）是双电台版预留，本工程不用 |
| nRESET | PB15 | 低有效 |
| BUSY | **PB5** | 每条命令前等它拉低 |
| DIO1 | **PA1** | 中断（`RADIO_DIOx` 指向 DIO1）；DIO2/DIO3 在 PA2/PA3，本 demo 未用 |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |
| ANT_SW / LED_RX / LED_TX | PB0 / PC0 / PC1 | 宏有定义，`hw-gpio.c` 里相关代码被注释掉，实际不驱动 |

> BUSY 在 **PB5**、DIO1 在 **PA1**，和 Ra-01S / Ra-01SC 系列（BUSY PA0、DIO1 PB1）**不一样**，换板时别照抄。

## 4. 默认射频参数（`User/main.h` 与 `main.c`）

| 参数 | 值 |
|------|-----|
| 频点 | 2426 MHz（`RF_FREQUENCY` = `RF_BL_ADV_CHANNEL_38`） |
| 发射功率 | 13 dBm（`TX_OUTPUT_POWER`，SX1281 规格书标称最高 +12.5 dBm，13 属超一档的设定，实际输出以规格书/实测为准） |
| 带宽 | 1600 kHz（`LORA_BW_1600`） |
| 扩频因子 | SF10 |
| 纠错码率 | 4/7 |
| 前导码 | 20 符号 |
| 载荷 | 20 字节（`BUFFER_SIZE`），首帧内容 `"SendTest_1"` |
| 超时 | TX 10000 ms / RX 1000 ms，tick 1 ms |
| 稳压 | `USE_DCDC` |

## 5. 运行方式

- `SEND_MODE 1`（默认）：`Radio.SendPayload()` 发 20 字节；每次 `OnTxDone` 再补发 5 字节 `"12345"`；`OnTxTimeout` 同样重发。
- `SEND_MODE 0`：`Radio.SetRx()` 进接收，`OnRxDone` 里打印 `Order number: n` 并计次。
- 串口会先打印版本横幅（"SX1281 LoRa_RX"、编译时间、芯片版本号 `GetFirmwareVersion()`）。
- 主循环是 `while(!Radio.GetIrqStatus()) Delay_ms(1);` + `SX1281ProcessIrqs()`，纯轮询中断标志。

## 6. 编译与烧录

Keil 打开 `Project.uvprojx`，Device `STM32F103C8`，宏 `USE_STDPERIPH_DRIVER`（`STM32F10X_MD` 由工程/头文件侧带入），Rebuild 后 ST-LINK 下载，串口 115200 看打印。

> 原工程是 **AC5**（`pCCUsed V5.06 update 7`）工程。本机只有 AC6，**未重新编译**；用 arm-none-eabi-gcc `-fsyntax-only` 检查时，`main.c`、`sx1281-hal.c`、`hw.c`、`hw-spi.c` 通过，但厂商代码有两处 AC5 下属警告、GCC 下报错的写法：
>
> 1. `SX1281/sx1281.c` 里 `#define RADIO_INIT_REGISTERS_VALUE { NULL }` 用 `NULL` 占位空寄存器表，以及第 294 行同类赋值；
> 2. `HW-SPL/hw-uart.c` 用了 `memset` 但没 `#include <string.h>`。
>
> 原厂包内自带 `Project.axf` / `Project.hex` 编译产物，说明 AC5 下可以正常编过。**这两处未改动**，保持原厂源码原样；正式 HEX 请本地 Keil Rebuild。

## 7. 与原厂包的差异

- 外层直接收成 `STM32F103C8T6-Demo/`，源码未改。
- 删掉包里自带的 `.git`（嵌套仓库，会把外层仓库搞乱）、`.vscode`、`Objects/`、`Listings/`、`DebugConfig/`、`Project.uvoptx`、`Project.uvguix.*`。
- `Target 1.BAT` 保留（原厂构建脚本）。
- 频点未改：SX1281 没有 sub-GHz 频段，2400~2500 MHz 是它唯一的工作范围。

## 8. 注意

- **先接天线再发射**；2.4 GHz 模组对天线匹配和地平面更敏感。
- **不要照抄 Ra-01S / Ra-01SC 的引脚或驱动**：SX1281 是另一套命令集（`SetPacketType` 支持 LoRa / GFSK / FLRC / BLE），`sx1281.c` 与 `sx126x.c`、`llcc68.c` 都不可互换。
- 2.4 GHz 与 Wi-Fi / BLE 同频，实测环境噪声大，拉距远不如 sub-GHz；官网 1.0 km 是空旷视距参考值。
- `Boards/nucleo-l476rg.h`、`HW-SPL/stm32l4xx_it.c` 是原厂从 STM32L4 工程搬过来的残留，未被工程引用，保留以便对照，不要去 include。
- 发射功率 13 dBm 已超过 SX1281 规格书的 12.5 dBm 上限，长期用建议改回 ≤12.5 dBm。
