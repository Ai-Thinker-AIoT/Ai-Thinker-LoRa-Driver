# Ra-01（SX1278，410 ~ 525 MHz）on STM32F103C8T6 —— 点对点 LED 控制

[![English](https://img.shields.io/badge/English-README-green)](README.md)

安信可官方 sx127xled 点对点控制 demo：一片板子收到 LoRa 数据后翻转板载 LED（PA8），另一片负责发。工程附带原厂预编译 HEX，可以不搭环境先验证硬件。

- 模组：Ra-01（SX1278）
- MCU：STM32F103C8T6，HSE 8 MHz → 72 MHz
- 工程：Keil MDK，`MDKProject/SX127xDriver.uvprojx`，Device `STM32F103C8`
- 串口：USART1 = PA9 (TX) / PA10 (RX)，115200-8-N-1
- 默认射频：470.5 MHz（`USE_BAND_433` 分支里写的是 CN470 频点），+20 dBm，BW 125 kHz，SF9，CR 4/5

---

## 1. 目录结构

```
STM32F103C8T6-LedControl/
├── USER/                      # main.c（LED 控制 + 状态机）、中断处理、时钟
├── radio/sx1276/              # Semtech SX1276 驱动
├── radio/radio.h              # Radio 抽象层
├── HAL/                       # sx1276-board.c/.h（本工程 RESET 在 PB14）、HAL_uart.c、delay
├── USMART/                    # 串口命令行调试
├── STM32F10x_FWLib/           # 标准外设库
├── CORE/                      # CMSIS
├── MDKProject/
│   ├── SX127xDriver.uvprojx
│   └── Objects/               # 原厂预编译产物：SX127xDriver.hex（64 KB，470.5 MHz 版本）
├── cleanTmpFile.bat
```

## 2. 引脚

| 信号 | STM32F103C8T6 | 说明 |
|------|---------------|------|
| CS (NSS) | PA4 | 软件片选 |
| SCK | PA5 | SPI1 |
| MISO | PA6 | SPI1 |
| MOSI | PA7 | SPI1 |
| RESET | **PB14** | 低有效（注意与 PingPong 示例的 PB10 不同） |
| DIO0 | PB0 | TxDone / RxDone |
| DIO1 | PB1 | RxTimeout |
| LED | PA8 | 板载 LED，推挽输出 |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

## 3. 默认射频参数

| 项目 | 值 | 位置 |
|------|-----|------|
| 频率 | 470.5 MHz（`470500000`） | `USER/main.c` 的 `RF_FREQUENCY` |
| 调制 | LoRa | `USE_MODEM_LORA` |
| 带宽 | 125 kHz | `LORA_BANDWIDTH 0` |
| 扩频因子 | SF9 | `LORA_SPREADING_FACTOR 9` |
| 编码率 | 4/5 | `LORA_CODINGRATE 1` |
| 前导码 | 8 符号 | `LORA_PREAMBLE_LENGTH` |
| 发射功率 | +20 dBm | `TX_OUTPUT_POWER` |
| 接收超时 | 5000 ms | `RX_TIMEOUT_VALUE` |
| 载荷 | 64 byte | `BUFFER_SIZE` |

## 4. 运行方式

- 代码里 `bool isMaster` 决定角色：`main()` 里默认 `true`（发送端），改成 `false` 即为接收端。
- 发送端上电后先把 `Buffer` 填成 `"hello"` 发一帧，之后按状态机循环；接收端每收到一帧，打印 `RxDone / rssi / snr / size / data`，并把 PA8 上的 LED 翻转闪烁一次。
- 状态机走 `LOWPOWER → RX → TX` 往复，收发之间调用 `Radio.Sleep()` 省电，串口可看到 `TxDone` / `RxDone` / `RxTIMEOUT` / `RX_ERROR`。

## 5. 编译与烧录

1. Keil 打开 `MDKProject/SX127xDriver.uvprojx`，Target `SX127xDriver`，Device `STM32F103C8`。
2. 预处理宏 `STM32F10X_MD, USE_STDPERIPH_DRIVER`，OutputName `SX127xDriver`，HEX 已勾选。
3. 想先验证硬件，可以直接烧 `MDKProject/Objects/SX127xDriver.hex`（原厂 470.5 MHz 版本，非本次重新编译）。
4. Rebuild 后新生成的 HEX 会覆盖 `Objects/` 里的同名文件，届时它就不再是原厂固件了。
5. 仓库根 `.gitignore` 忽略了 `**/Objects/` 与 `*.hex`，要提交这份原厂固件得 `git add -f`。

> 该工程是 ARM Compiler 5（AC5）工程；只装 AC6 的机器需要在 Options for Target 里切换编译器。

## 6. 与原厂包的差异

- zip 内容直接作为本目录，外层没有多余嵌套；源码未改动。
- 清掉 J-Link 日志、`.vscode`、GUI 布局文件，保留 `Objects/` 里的原厂 HEX。
- 原厂《SX127x 驱动使用说明 V1.0.0.0》由本仓库 SX127x 工程共用，已统一放在 [`Docs/SX127x-Driver-Manual-V1.0.0.0.pdf`](../../Docs/SX127x-Driver-Manual-V1.0.0.0.pdf)（原厂中文文件名是 GBK，已重命名，内容不变）。

## 7. 注意

- **先接天线再发射**；空载发射会损伤 PA。
- 470.5 MHz 属于中国 470~510 MHz 微功率短距频段，发射功率与占空比有法规限制，写产品前按当地要求核对（本示例默认 +20 dBm，仅用于实验室拉距）。
- LED 极性按板载接法：`led_set_level(1)` 输出高、`0` 输出低，实际亮灭取决于板上 LED 是高电平点亮还是低电平点亮，换板请自行确认。
- 本工程 RESET 用 PB14，接线时不要照抄 PingPong 示例的 PB10。
