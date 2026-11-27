# Ra-01（SX1278，410 ~ 525 MHz）on STM32F103C8T6 —— 串口收发示例

[![English](https://img.shields.io/badge/English-README-green)](README.md)

安信可官方 `loradriversdk-v2.0.0` 的 STM32F103C8T6 版本：自带精简 SX127X 驱动 + 三个 example（发送 / 接收 / CAD 信道检测），串口打印运行日志，是最适合先跑通链路的一份代码。

- 模组：Ra-01（SX1278，410 ~ 525 MHz，+20 dBm）
- MCU：STM32F103C8T6，HSE 8 MHz → PLL → 72 MHz
- 工程：Keil MDK，`project/sx127xDriverSDK.uvprojx`，Device `STM32F103C8`
- 串口：USART2 = PA2 (TX) / PA3 (RX)，115200-8-N-1
- 默认射频：435 MHz，+20 dBm，BW 125 kHz，SF12，CR 4/5

---

## 1. 目录结构

```
STM32F103C8T6-Demo/
├── main/                      # main.c、启动与时钟、fputc 重定向到 USART2
├── SX127X/
│   ├── HAL/                   # SPI1 / NSS / RESET / DIO 的板级实现
│   ├── radio/                 # sx127x_driver.c/.h、sx1276-LoRa.h（寄存器与 LoRa 配置表）
│   └── example/               # example_TX / example_RX / example_CAD
├── STM32F10x_FWLib/           # 标准外设库
├── CORE/                      # CMSIS
├── project/                   # sx127xDriverSDK.uvprojx（Keil 工程）
```

## 2. 引脚

| 信号 | STM32F103C8T6 | 说明 |
|------|---------------|------|
| NSS (CS) | PA4 | 软件片选，低有效 |
| SCK | PA5 | SPI1，72 MHz / 8 = 9 MHz |
| MISO | PA6 | SPI1 |
| MOSI | PA7 | SPI1 |
| RESET | PB10 | 低有效 |
| DIO0 | PB0 | 收发完成中断 |
| DIO1 | PB1 | 接收超时中断 |
| DIO3 / DIO4 | PA1 / PA0 | 保留，未参与主流程 |
| USART2 TX / RX | PA2 / PA3 | 115200-8-N-1，日志输出 |

> 工程里关掉了 JTAG（`GPIO_Remap_SWJ_JTAGDisable`），保留 SWD，ST-LINK 仍可下载调试。

## 3. 默认射频参数

| 项目 | 值 | 位置 |
|------|-----|------|
| 频率 | 435 MHz（`435000000`） | `main/main.c` 的 `tLoRaSettings stting` |
| 发射功率 | +20 dBm | 同上 |
| 带宽 | 125 kHz（索引 7） | 同上 |
| 扩频因子 | SF12 | 同上 |
| 编码率 | 4/5（1） | 同上 |
| 前导码 | 0x0005 | 同上 |
| 上电自检 | 读 `RegFrfMsb(0x06)` 应为 `0x6C`，否则打印 SPI 错误并重试 | `sx127xInit()` |

`tLoRaSettings` 的顺序是 `{RFFrequency, Power, SignalBw, SpreadingFactor, ErrorCoding, PreambleLength}`，改参数时**按位对齐**，不要按先后语义猜。

## 4. 运行方式

- `main.c` 顶部 `#define TEST_MOD 1`：单机自测模式，循环跑 `exampleTx()`（发送后等 1 s 再发）。
  - 把循环体换成 `exampleRx()` 即为循环接收；换成 `exampleCAD()` 为 CAD（信道活动检测）循环。
- `#define TEST_MOD 0`：主从模式，再用 `IS_TX_MOD` 选 `1` 发送 / `0` 接收。
- 两片板子一对：一片 TX、一片 RX，串口应打印 `send ok` / `rx done len / payload`。

## 5. 编译与烧录

1. Keil 打开 `project/sx127xDriverSDK.uvprojx`，Target `SX127xDriver`，Device `STM32F103C8`。
2. 预处理宏：`STM32F10X_MD, USE_STDPERIPH_DRIVER`；OutputName `sx127xDriverSDK`，已勾选生成 HEX。
3. Rebuild → ST-LINK 下载（3V3 / SWDIO / SWCLK / GND）。
4. 串口 115200 打开，能看到 `version:2.0.0`、`spi init ok`、`init OK`。

> 该工程是 ARM Compiler 5（AC5）工程。本机只装了 AC6 时，Keil 会提示 “Default Compiler Version 5 不可用”，需在 Options for Target → Target 里切到 AC6 或补装 AC5。

## 6. 与原厂包的差异

- 目录整体保留原厂结构，只把外层 `loradriversdk-v2.0.0/LoRaDriverSDK` 收成一层 `STM32F103C8T6-Demo/`。
- 清掉了 JLink 日志、`.vscode`、编译中间产物等环境残留。
- 原厂《RA0102 串口 demo 说明 V2.0.0》由三款模组共用，已统一放在仓库 [`Docs/RA0102-UART-Demo-Manual-V2.0.0.pdf`](../../Docs/RA0102-UART-Demo-Manual-V2.0.0.pdf)（原厂 zip 内文件名是 GBK，已重命名，内容不变）。

## 7. 注意

- **先接天线再发射**，空载发射会损伤 PA。
- 标称 +20 dBm 出厂即 `PA_BOOST`；若改小功率（< +17 dBm）建议走 RFO 引脚。
- 435 MHz 属于 433 段免许可频段，各国限值不同，量产前按当地法规确认占空比与 EIRP。
- `exampleTx()` 是阻塞发送、`sx127xRx()` 是带超时的阻塞接收，长时间不收发时可用 `SX127xSetOpMode(LORA_OPMODE_SLEEP)` 降功耗。
