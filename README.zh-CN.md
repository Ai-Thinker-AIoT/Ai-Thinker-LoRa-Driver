<div align="center">

# Ai-Thinker LoRa Series Driver

</div>

[![English](https://img.shields.io/badge/English-README-blue)](README.md)

**LoRa Series Driver**（仓库名 `Ai-Thinker-LoRa-Driver`）—— 安信可 LoRa 模组的驱动与示例固件仓库。正文按**射频芯片**分类：SX127x、SX126x、LLCC68、SX1281 四个系列共 14 款模组。Sub-1G 与 2.4 GHz 都在这里，换模组不用换仓库。

> 模组规格书、引脚图、认证资料见各模组官网页面。本仓库只放驱动与示例固件，硬件参数以官网为准。原厂说明放在 [`Docs/`](Docs/)：RA0102 串口 demo、SX127x 驱动手册、SX126x 与 LLCC68 串口 demo。

---

## 1. SX127x 系列

> 模组：[Ra-01](https://docs.ai-thinker.com/ra-01/) · [Ra-01H](https://docs.ai-thinker.com/ra-01h/) · [Ra-02](https://docs.ai-thinker.com/ra-02/)

三款模组、两套射频：**Ra-01** 与 **Ra-02** 为 **SX1278**（410 ~ 525 MHz），**Ra-01H** 为 **SX1276**（803 ~ 930 MHz）；均支持 LoRa / (G)FSK / OOK。Ra-01 与 Ra-02 的射频部分完全相同，同一份 SX1278 驱动、同一套寄存器配置可以直接通用。

### 1.1 模组

| 模组 | 目录 | 射频芯片 | 频段 | 尺寸 (mm) | 天线 | 参考拉距 |
|------|------|----------|------|-----------|------|----------|
| Ra-01 | [`Ra-01/`](Ra-01/) | SX1278 | 410 ~ 525 MHz | 17 × 16 × 3.2 | 通孔 / 半孔 | 2.8 km（弹簧天线） |
| Ra-01H | [`Ra-01H/`](Ra-01H/) | SX1276 | 803 ~ 930 MHz | 17 × 16 × 3.2 | 半孔 / 通孔 | 2.8 km（弹簧天线） |
| Ra-02 | [`Ra-02/`](Ra-02/) | SX1278 | 410 ~ 525 MHz | 17 × 16 × 3.2 | IPEX 1 代座子 | 4.0 km（吸盘天线） |

### 1.2 工程

| 模组 | 目录 | MCU | 内容 | 频点 |
|------|------|-----|------|------|
| Ra-01 | [`Ra-01/STM32F103C8T6-Demo`](Ra-01/STM32F103C8T6-Demo/) | STM32F103C8T6 | 官方 loradriversdk v2.0.0：串口收发 + TX/RX/CAD | 435 MHz |
| Ra-01 | [`Ra-01/STM32F103C8T6-PingPong`](Ra-01/STM32F103C8T6-PingPong/) | STM32F103C8T6 | 官方 sx127xdriver v1.0.0：PING/PONG 自动主从 | 434 MHz |
| Ra-01 | [`Ra-01/STM32F103C8T6-LedControl`](Ra-01/STM32F103C8T6-LedControl/) | STM32F103C8T6 | 官方 sx127xled 点对点控制（保留原厂 HEX） | 470.5 MHz |
| Ra-01 | [`Ra-01/STM32F103C8T6-CubeMX-PingPong`](Ra-01/STM32F103C8T6-CubeMX-PingPong/) | STM32F103C8T6 | CubeMX + HAL 重建版，搭建过程见工程 README | 470 MHz |
| Ra-02 | [`Ra-02/`](Ra-02/) | — | 索引：共用 `Ra-01/` 的四个工程（只差天线形式） | 435 / 434 / 470.5 / 470 MHz |

> `Ra-02/` 不复制代码：工程本体只保留在 `Ra-01/`，改一处两边同步生效。

![PING/PONG 串口打印 —— Ra-01/STM32F103C8T6-CubeMX-PingPong](Assets/CubeMX-PingPong/pingpong-serial-log-master-slave.png)

*`Ra-01/STM32F103C8T6-CubeMX-PingPong`（SX1278，470 MHz）：左主机、右从机。*

### 1.3 选型与注意

- 400 MHz 段选 Ra-01（要焊天线）或 Ra-02（要能换天线）；800/900 MHz 段只有 Ra-01H。
- Ra-01H 的 868 MHz 派生工程补了 SX1276 的 LF/HF 前端切换与 `RegDetectOptimize`，**只适用于 Ra-01H 硬件**，不能直接烧到 Ra-01 / Ra-02。

---

## 2. SX126x 系列

> 模组：[Ra-01S](https://docs.ai-thinker.com/ra-01s/) · [Ra-01S-P](https://docs.ai-thinker.com/ra-01s-p/) · [Ra-01SH](https://docs.ai-thinker.com/ra-01sh/) · [Ra-01SH-P](https://docs.ai-thinker.com/ra-01sh-p/)

四款模组：**Ra-01S** 为 **SX126x**（410 ~ 525 MHz），**Ra-01SH** 为 **SX1262**（803 ~ 930 MHz）；`-P` 后缀为**外置 PA 大功率版**。均支持 LoRa / (G)FSK。标准包与 -P 包**不能互换**：-P 包把芯片侧功率压到 -9 ~ +3 dBm，并在驱动里硬钳位。

### 2.1 模组

| 模组 | 目录 | 射频芯片 | 频段 | 功率档 | 尺寸 (mm) | 天线 | 参考拉距 |
|------|------|----------|------|--------|-----------|------|----------|
| Ra-01S | [`Ra-01S/`](Ra-01S/) | SX126x | 410 ~ 525 MHz | 标准 | 17 × 16 × 3.2 | 通孔 / 半孔 / IPEX | 2.8 km（弹簧天线） |
| Ra-01S-P | [`Ra-01S-P/`](Ra-01S-P/) | SX126x + 外置 PA | 410 ~ 525 MHz | **大功率** | 17 × 16 × 3.2 | 通孔 / 半孔 / IPEX | **> 6.7 km**（吸盘天线） |
| Ra-01SH | [`Ra-01SH/`](Ra-01SH/) | SX1262 | 803 ~ 930 MHz | 标准 | 17 × 16 × 3.2 | 通孔 / 半孔 / IPEX | 2.8 km（弹簧天线） |
| Ra-01SH-P | [`Ra-01SH-P/`](Ra-01SH-P/) | SX1262 + 外置 PA | 803 ~ 930 MHz | **大功率** | 17 × 16 × 3.2 | 通孔 / 半孔 / IPEX | **> 10 km**（吸盘天线） |

### 2.2 工程

| 模组 | 目录 | MCU | 内容 | 频点 |
|------|------|-----|------|------|
| Ra-01S | [`Ra-01S/STM32F103C8T6-Demo`](Ra-01S/STM32F103C8T6-Demo/) | STM32F103C8T6 | 官网串口 demo：宏切换持续发送 / 循环接收，UART 打印 RSSI/SNR | 470.5 MHz |
| Ra-01S-P | [`Ra-01S-P/STM32F103C8T6-Demo`](Ra-01S-P/STM32F103C8T6-Demo/) | STM32F103C8T6 | -P 专用包：芯片侧 3 dBm + `radio.c` 钳位 ≤ 3 dBm，放大由外置 PA 完成 | 470.5 MHz |

### 2.3 选型与注意

- 400 MHz 段用 Ra-01S / Ra-01S-P，800/900 MHz 段用 Ra-01SH / Ra-01SH-P。要距离就上 -P，但发射电流、供电能力、散热与占空比都要按大功率重新核算；-P 的增益来自外置 PA，不是芯片本身。
- 驱动必须先等 **BUSY** 拉低再发命令，否则会出现“命令偶尔不生效”；上电后、首次收发前必须按频段做一次 **`CalibrateImage`**，漏掉会掉十几 dB 灵敏度。

---

## 3. LLCC68 系列

> 模组：[Ra-01SC](https://docs.ai-thinker.com/ra-01sc/) · [Ra-01SC-P](https://docs.ai-thinker.com/ra-01sc-p/) · [Ra-01SCH](https://docs.ai-thinker.com/ra-01sch/) · [Ra-01SCH-P](https://docs.ai-thinker.com/ra-01sch-p/) · [Ra-03SCH](https://docs.ai-thinker.com/ra-03sch/)

五款模组，射频为 **LLCC68**（SX1262 的低成本精简版，**只支持 LoRa**），命令集与 SX126x 高度兼容。`-P` 为外置 PA 大功率版；**Ra-03SCH** 是更小更薄的 900 MHz 版本，尺寸 19.4 × 18.4 × 2.6 mm，只有半孔 / 通孔天线。

### 3.1 模组

| 模组 | 目录 | 射频芯片 | 频段 | 功率档 | 尺寸 (mm) | 天线 | 参考拉距 |
|------|------|----------|------|--------|-----------|------|----------|
| Ra-01SC | [`Ra-01SC/`](Ra-01SC/) | LLCC68 | 410 ~ 525 MHz | 标准 | 17 × 16 × 3.2 | 通孔 / 半孔 / IPEX | 4.7 km（吸盘天线） |
| Ra-01SC-P | [`Ra-01SC-P/`](Ra-01SC-P/) | LLCC68 + 外置 PA | 410 ~ 525 MHz | **大功率** | 17 × 16 × 3.2 | 通孔 / 半孔 / IPEX | **> 6.7 km**（吸盘天线） |
| Ra-01SCH | [`Ra-01SCH/`](Ra-01SCH/) | LLCC68 | 803 ~ 930 MHz | 标准 | 17 × 16 × 3.2 | IPEX / 半孔 / 通孔 | 4.7 km（吸盘天线） |
| Ra-01SCH-P | [`Ra-01SCH-P/`](Ra-01SCH-P/) | LLCC68 + 外置 PA | 803 ~ 930 MHz | **大功率** | 17 × 16 × 3.2 | 通孔 / 半孔 / IPEX | **> 10 km**（吸盘天线） |
| Ra-03SCH | [`Ra-03SCH/`](Ra-03SCH/) | LLCC68 | 803 ~ 930 MHz | 标准 | **19.4 × 18.4 × 2.6** | 半孔 / 通孔 | 5.1 km（吸盘天线） |

### 3.2 工程

| 模组 | 目录 | MCU | 内容 | 频点 |
|------|------|-----|------|------|
| Ra-01SC | [`Ra-01SC/STM32F103C8T6-Demo`](Ra-01SC/STM32F103C8T6-Demo/) | STM32F103C8T6 | 官网 LLCC68 串口 demo：宏切换持续发送 / 循环接收 | 470.5 MHz |
| Ra-01SC | [`Ra-01SC/STM32F103C8T6-CubeMX-PingPong`](Ra-01SC/STM32F103C8T6-CubeMX-PingPong/) | STM32F103C8T6 | 同一套收发用例的 CubeMX + HAL 重建版 | 470.5 MHz |
| Ra-01SC-P | [`Ra-01SC-P/STM32F103C8T6-Demo`](Ra-01SC-P/STM32F103C8T6-Demo/) | STM32F103C8T6 | -P 专用包（芯片侧 -9 ~ +3 dBm），放大由外置 PA 完成 | 470.5 MHz |

![收发串口打印 —— Ra-01SC/STM32F103C8T6-CubeMX-PingPong](Assets/CubeMX-PingPong/txrx-serial-log.png)

*`Ra-01SC/STM32F103C8T6-CubeMX-PingPong`（LLCC68，470.5 MHz）：左发送端、右接收端。*

### 3.3 选型与注意

- 400 MHz 段用 Ra-01SC / Ra-01SC-P，800/900 MHz 段用 Ra-01SCH / Ra-01SCH-P；要更小更薄、且不需要 IPEX 时选 Ra-03SCH。
- 驱动不要调用 `SetPacketType(FSK)`（LLCC68 不支持，可能卡在 BUSY）；`CalibrateImage` 的区间参数要按 400 MHz / 900 MHz 模组分别给；`SetPaConfig` 的 `deviceSel` 与 SX1262 不同，填错会直接没有输出。

---

## 4. SX1281 系列

> 模组：[Ra-05](https://docs.ai-thinker.com/ra-05/) · [Ra-05U](https://docs.ai-thinker.com/ra-05u/)

两款 **2.4 GHz** 模组，射频为 **SX1281**（2400 ~ 2500 MHz），支持 LoRa 与 FLRC 两种调制。**Ra-05** 为板载天线（24 × 15 × 3.1 mm），**Ra-05U** 为 IPEX 1 代座子（17.8 × 15 × 3.1 mm），配胶棒天线空旷视距约 1.0 km。

### 4.1 模组

| 模组 | 目录 | 射频芯片 | 频段 | 尺寸 (mm) | 天线 | 参考拉距 |
|------|------|----------|------|-----------|------|----------|
| Ra-05 | [`Ra-05/`](Ra-05/) | SX1281 | 2400 ~ 2500 MHz | **24 × 15 × 3.1** | 板载天线 | 随板型而定 |
| Ra-05U | [`Ra-05U/`](Ra-05U/) | SX1281 | 2400 ~ 2500 MHz | **17.8 × 15 × 3.1** | IPEX 1 代座子 | 1.0 km（胶棒天线） |

### 4.2 工程

| 模组 | 目录 | MCU | 内容 | 频点 |
|------|------|-----|------|------|
| Ra-05 | [`Ra-05/STM32F103C8T6-Demo`](Ra-05/STM32F103C8T6-Demo/) | STM32F103C8T6 | 官网 SX1281 demo：SEND_MODE 宏切换发送 / 接收，UART 打印 IRQ 事件 | 2426 MHz |
| Ra-05 | [`Ra-05/AI8051U-Demo`](Ra-05/AI8051U-Demo/) | AI8051U | 8051 移植版：Keil C51，SPI1 + T0 延时，UART1 自检与心跳 | 2426 MHz |
| Ra-05U | [`Ra-05U/`](Ra-05U/) | — | 索引：共用 `Ra-05/` 的两个工程（只差天线形式） | 2426 MHz |

![收发串口日志 —— Ra-05/AI8051U-Demo](Assets/AI8051U-Demo/txrx-serial-log.png)

*`Ra-05/AI8051U-Demo`（SX1281，AI8051U，9600 波特率）：左发送、右接收，2426 MHz 台面距离。*

### 4.3 选型与注意

- 要免焊接、体积小、成本低选 Ra-05（板载天线直接出成品）；要换天线、做天线对比或拉距测试选 Ra-05U。两者代码完全相同，改 `Ra-05/` 一处两边同步生效。
- 2.4 GHz 的链路预算比 Sub-1G 差不少，按 1 km 量级规划，别拿 433 MHz 的 2.8 km 去对标；SX1281 芯片内部 PA 上限约 +13 dBm。
- 驱动上 `sx126x.c` 不能改名当 `sx128x.c` 用（opcode 不同）；LoRa 在 BW 203/406 kHz 且 SF 较大时必须开 LDRO；FLRC 的 `SetPacketParams` 字段与 LoRa 完全不同。

---

## 5. 已收录四套射频的驱动差异

| 项目 | SX127x（Ra-01 系列） | SX126x（Ra-01S 系列） | LLCC68（Ra-01SC 系列） | SX1281（Ra-05 系列） |
|------|----------------------|------------------------|------------------------|----------------------|
| SPI 形态 | 寄存器读写（`RegAddr + R/W`） | **命令式**（opcode + 参数 + 数据缓冲） | 与 SX126x 相同 | 命令式，**opcode 与 SX126x 不同** |
| 握手信号 | 无 | **BUSY**：每条命令前必须等它拉低 | 同 SX126x | 同 SX126x |
| 中断 | DIO0 ~ DIO5 多路映射 | **单根 DIO1**，靠 `SetDioIrqParams` 映射 | 同 SX126x | 单根 DIO1 |
| 晶振 | 外部 32 MHz | 常用 **TCXO**，`SetDio3AsTcxoCtrl` 供电 | 同 SX126x | TCXO（DIO3 供电） |
| 稳压 | LDO | `SetRegulatorMode` 可选 LDO / DC-DC | 同 SX126x | 可选 LDO / DC-DC |
| 功率 | `RegPaConfig` + `RegPaDac` | `SetPaConfig` + `SetTxParams`（+22 dBm） | 同 SX126x，**注意 `deviceSel`** | `SetTxParams`（约 +13 dBm） |
| 校准 | 无 | **`CalibrateImage`** 按频段做一次 | 同 SX126x，区间按模组频段 | **`CalibrateImage`** 按 2.4 GHz 区间 |
| 调制 | LoRa / (G)FSK / OOK | LoRa / (G)FSK | **仅 LoRa** | LoRa / FLRC（无普通 GFSK 长包模式） |

---

## 6. 硬件与接口共性

| 信号 | 说明 |
|------|------|
| 3.3V / GND | **3.3 V only**，严禁 5 V；标准版发射峰值约 120 mA，**-P 版按外置 PA 峰值留余量（建议 1 A 级）** |
| NSS（CS） | SPI 片选，低有效 |
| SCK / MOSI / MISO | SPI，模式 0；SX127x 最高 10 MHz，SX126x 最高 16 MHz |
| BUSY | SX126x / LLCC68 / SX1281 的模组输出，高表示忙；SX127x 无此信号 |
| RESET | 复位，低有效 |
| DIO0 | SX127x 常用作 TxDone / RxDone 中断 |
| DIO1 | SX126x / LLCC68 / SX1281 的中断输出（TxDone / RxDone / Timeout / CadDone 等） |
| DIO2 / DIO3 | 部分模组用于收发通道切换 / TCXO 供电，按官网引脚图确认 |
| ANT | 通孔 / 半孔焊盘，或 IPEX 1 代座子；Ra-05 为板载天线 |

- 全部为 **3.3 V 电平**，接 5 V MCU 必须做电平转换。
- 具体引脚序号、机械尺寸、焊盘公差以各模组官网引脚图为准，不同批次可能有调整。

---

## 7. 频段与合规

| 系列 | 模组 | 频段 | 常见使用频点 |
|------|------|------|--------------|
| SX127x | Ra-01 / Ra-02 | 410 ~ 525 MHz | 433.0 / 433.92 / 470.0 / 490.0 MHz |
| SX127x | Ra-01H | 803 ~ 930 MHz | 868.0 / 915.0 MHz |
| SX126x | Ra-01S / Ra-01S-P | 410 ~ 525 MHz | 433.0 / 433.92 / 470.0 / 490.0 MHz |
| SX126x | Ra-01SH / Ra-01SH-P | 803 ~ 930 MHz | 868.0 / 915.0 MHz |
| LLCC68 | Ra-01SC / Ra-01SC-P | 410 ~ 525 MHz | 433.0 / 433.92 / 470.0 / 490.0 MHz |
| LLCC68 | Ra-01SCH / Ra-01SCH-P / Ra-03SCH | 803 ~ 930 MHz | 868.0 / 915.0 MHz |
| SX1281 | Ra-05 / Ra-05U | 2400 ~ 2500 MHz | 2426 MHz（示例） |

- 发射功率、占空比、信道必须符合当地法规（中国大陆走 SRRC，欧洲走 ETSI EN 300 220，北美走 FCC Part 15.247）。
- **-P 版尤其注意**：输出功率越高，越容易超过当地 ERP/EIRP 限值（EU 868 一般 14 dBm ERP、占空比 ≤ 1%）。
- 2.4 GHz 段在国内属微功率短距离设备，功率与天线增益有明确限制，做认证前先核对。
- 拉距数据是厂商在空旷视距下的参考值，实际取决于天线高度、遮挡、速率与扩频因子，**不要当验收指标**。

---

## 8. 编译与烧录

各工程目录内自带 README（目录结构、引脚、射频参数、编译烧录、注意事项），按那份操作即可。仓库统一口径：

1. STM32F103C8T6 标准外设库工程为 **Keil MDK / ARM Compiler 5**，Target 为 `STM32F103C8`，预处理宏 `STM32F10X_MD, USE_STDPERIPH_DRIVER`；CubeMX 工程为 HAL 库；`AI8051U-Demo` 为 Keil C51 工程。只装 AC6 的机器需要在 Options for Target 里切换编译器。
2. 驱动代码统一放在各工程的 `radio/`、`SX127X/` 或 `SX1281/` 下，文件名按系列固定为 `sx127x.c/.h`、`sx1276.c/.h`、`sx126x.c/.h`、`llcc68.c/.h`、`sx1281.c/.h`。
3. 预编译固件放各自的 `Objects/`，命名 `<MCU>-<模组>-<角色>.hex`；根 `.gitignore` 忽略 `**/Objects/` 与 `*.hex`，要入库得 `git add -f`。

---

## 9. 说明

- 本仓库不复述官网规格书内容，参数以 [docs.ai-thinker.com](https://docs.ai-thinker.com/) 各模组页面为准。
- 天线是这类模组最容易被忽略的一环：Ra-01 / Ra-01H 焊接天线时地平面不足会直接损失几个 dB；Ra-02 / Ra-05U 用 IPEX 转接时注意馈线阻抗 50 Ω；Ra-05 的板载天线装进金属壳可能直接掉 10 dB。
- 大功率模组的散热与供电不是“小事”：连续发射时 PA 与匹配网络会明显发热，天线驻波差会直接反映成温升和效率下降。
- 仓库内工程若标注“实测”，均指同一块板、同一天线条件下的相对结果，不作为器件保证值。
