# Ra-01（SX1278，410 ~ 525 MHz）on STM32F103C8T6 —— PING/PONG 自动收发

[![English](https://img.shields.io/badge/English-README-green)](README.md)

Semtech 官方 SX1276/127x 驱动（`sx127xdriver-v1.0.0`）在 STM32F103C8T6 上的移植版：跑经典的 PING/PONG 示例，两块板子上电后自动分出主机/从机并互相回包，串口打印过程日志。驱动层完整（LoRa + FSK + 单载波 + CAD 都在里面），适合当自己写业务逻辑的底座。

- 模组：Ra-01（SX1278）
- MCU：STM32F103C8T6，HSE 8 MHz → 72 MHz
- 工程：Keil MDK，`MDKProject/SX127xDriver.uvprojx`，Device `STM32F103C8`
- 串口：USART1 = PA9 (TX) / PA10 (RX)，115200-8-N-1
- 默认射频：434 MHz，+20 dBm，BW 125 kHz，SF7，CR 4/5

---

## 1. 目录结构

```
STM32F103C8T6-PingPong/
├── USER/                      # main.c（PING/PONG 状态机）、stm32f10x_it.c、system_stm32f10x.c
├── radio/
│   ├── sx1276/                # sx1276.c/.h、sx1276Regs-LoRa.h、sx1276Regs-Fsk.h（Semtech 原版驱动）
│   └── radio.h                # Radio 抽象层（Init / SetChannel / Send / Rx / CAD ...）
├── HAL/                       # sx1276-board.c/.h（SPI1、RESET、DIO、天线开关）、HAL_uart.c、delay
├── USMART/                    # 串口命令行调试组件（可在串口直接调函数）
├── STM32F10x_FWLib/           # 标准外设库
├── CORE/                      # CMSIS
├── MDKProject/                # SX127xDriver.uvprojx
├── cleanTmpFile.bat           # 原厂附带的清理脚本
```

## 2. 引脚

| 信号 | STM32F103C8T6 | 说明 |
|------|---------------|------|
| CS (NSS) | PA4 | 软件片选 |
| SCK | PA5 | SPI1 |
| MISO | PA6 | SPI1 |
| MOSI | PA7 | SPI1 |
| RESET | PB10 | 低有效 |
| DIO0 | PB0 | TxDone / RxDone |
| DIO1 | PB1 | RxTimeout |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

## 3. 默认射频参数

| 项目 | 值 | 位置 |
|------|-----|------|
| 频率 | 434 MHz（`434000000`） | `USER/main.c` 的 `RF_FREQUENCY`（由 `USE_BAND_433` 选分支） |
| 调制 | LoRa（`USE_MODEM_LORA`） | 同上 |
| 带宽 | 125 kHz（`LORA_BANDWIDTH 0`） | 同上 |
| 扩频因子 | SF7 | `LORA_SPREADING_FACTOR` |
| 编码率 | 4/5 | `LORA_CODINGRATE 1` |
| 前导码 | 8 符号 | `LORA_PREAMBLE_LENGTH` |
| 发射功率 | +20 dBm | `TX_OUTPUT_POWER`，板级固定走 PA_BOOST |
| 有效载荷 | 64 byte（PING 后填充递增字节） | `BUFFER_SIZE` |
| 接收超时 | 1000 ms | `RX_TIMEOUT_VALUE` |

频段还可以切成 `USE_BAND_780` / `USE_BAND_868` / `USE_BAND_915`，只改 `main.c` 顶部一个宏即可（对应频点在同一文件里已列好）。

## 4. 运行方式

1. 两块 Ra-01 板子上电，串口都会先打印 `this is master`（`isMaster` 初值为 `true`）。
2. 主机 `Radio.Send("PING…")`；从机收到 PING 回 `PONG`；主机收 PONG 继续发下一帧。
3. 若某个"主机"先收到了 PING（说明对端已在发），它会自动降级为从机（`isMaster = false`），所以两边都上电也能自己收敛出主从关系。
4. 串口可用 USMART 直接调函数，例如 `testFun(1,"abc")`，会打印 RSSI 便于现场调天线。

## 5. 编译与烧录

1. Keil 打开 `MDKProject/SX127xDriver.uvprojx`，Target `SX127xDriver`，Device `STM32F103C8`。
2. 预处理宏：`STM32F10X_MD, USE_STDPERIPH_DRIVER`；OutputName `SX127xDriver`，已勾选生成 HEX。
3. Rebuild → ST-LINK 下载，串口 115200 观察。
4. 两地测试时把 `LORA_BANDWIDTH` 调到 2（500 kHz）或把 SF 提到 9~10，可明显改善低速率下的链路余量。

> 该工程是 ARM Compiler 5（AC5）工程，只装 AC6 的机器需要在 Options for Target 里切换编译器版本。

## 6. 与原厂包的差异

- 外层目录由 `sx127xdriver-v1.0.0/` 收成 `STM32F103C8T6-PingPong/`，源码未改动。
- 清掉 J-Link 日志、`.vscode`、编译中间产物。
- 原厂《SX127x 驱动使用说明 V1.0.0.0》由本仓库 SX127x 工程共用，已统一放在 [`Docs/SX127x-Driver-Manual-V1.0.0.0.pdf`](../../Docs/SX127x-Driver-Manual-V1.0.0.0.pdf)（原厂中文文件名是 GBK，已重命名，内容不变）。

## 7. 注意

- **先接天线再发射**；+20 dBm 走 PA_BOOST，空载会打坏 PA。
- PING/PONG 是"收到就回"的闭环，两板距离拉远后若长期 `RxTIMEOUT`，先查天线与供电，再降 SF/带宽。
- 驱动里 `SX1276GetPaSelect()` 在本板固定返回 `PA_BOOST`（原厂板没有引出 RFO），改硬件时记得同步。
