<div align="center">

# Ai-Thinker Ra-01 Series Driver

</div>

[![English](https://img.shields.io/badge/English-README-blue)](README.md)

**Ra-01 Series Driver** —— 安信可 **Ra-01 / Ra-01H / Ra-02** 三款 LoRa 模组的驱动与示例固件仓库。三个模组、两套射频芯片：**Ra-01** 与 **Ra-02** 用 **SX1278**（410 MHz ~ 525 MHz），**Ra-01H** 用 **SX1276**（803 MHz ~ 930 MHz）。

> 模组规格书、引脚图、认证资料等官方文档见各模组官网页面（下文逐个列出）。本仓库只放驱动与示例固件，硬件参数以官网为准。三款模组共用的原厂《RA0102 串口 demo 说明 V2.0.0》放在 [`Docs/`](Docs/)。

---

## 1. 仓库结构

### [Ra-01](https://docs.ai-thinker.com/ra-01/)

> 目录：[`Ra-01/`](Ra-01/)

| 项目 | 参数 |
|------|------|
| 射频芯片 | SX1278 |
| 频段 | 410 MHz ~ 525 MHz |
| 调制方式 | LoRa / (G)FSK / OOK |
| 尺寸 | 17 × 16 × 3.2 mm |
| 天线形式 | 通孔 / 半孔 |
| 参考拉距 | 搭配弹簧天线约 2.8 km |

### [Ra-01H](https://docs.ai-thinker.com/ra-01h/)

> 目录：[`Ra-01H/`](Ra-01H/)

| 项目 | 参数 |
|------|------|
| 射频芯片 | SX1276 |
| 频段 | 803 MHz ~ 930 MHz |
| 调制方式 | LoRa / (G)FSK / OOK |
| 尺寸 | 17 × 16 × 3.2 mm |
| 天线形式 | 半孔 / 通孔 |
| 参考拉距 | 搭配弹簧天线约 2.8 km |

### [Ra-02](https://docs.ai-thinker.com/ra-02/)

> 目录：[`Ra-02/`](Ra-02/)

| 项目 | 参数 |
|------|------|
| 射频芯片 | SX1278 |
| 频段 | 410 MHz ~ 525 MHz |
| 调制方式 | LoRa / (G)FSK / OOK |
| 尺寸 | 17 × 16 × 3.2 mm |
| 天线形式 | IPEX 1 代座子 |
| 参考拉距 | 搭配吸盘天线约 4.0 km |

### 已收录的 STM32F103C8T6 工程

| 模组 | 目录 | 内容 | 频点 |
|------|------|------|------|
| `Ra-01/` | `STM32F103C8T6-Demo` | 官方 loradriversdk v2.0.0：串口收发 + TX/RX/CAD | 435 MHz |
| `Ra-01/` | `STM32F103C8T6-PingPong` | 官方 sx127xdriver v1.0.0：PING/PONG 自动主从 | 434 MHz |
| `Ra-01/` | `STM32F103C8T6-LedControl` | 官方 sx127xled 点对点控制（保留原厂预编译 HEX） | 470.5 MHz |
| `Ra-01H/` | `STM32F103C8T6-Demo` | 上述收发 Demo 的 868 MHz 版 | 868 MHz |
| `Ra-01H/` | `STM32F103C8T6-PingPong` | 上述 PingPong 的 868 MHz 版 | 868 MHz |
| `Ra-01H/` | `STM32F103C8T6-LedControl` | 上述 LED 示例的 868 MHz 版 | 868 MHz |
| [`Ra-02/`](Ra-02/) | [`Demo`](Ra-01/STM32F103C8T6-Demo) / [`PingPong`](Ra-01/STM32F103C8T6-PingPong) / [`LedControl`](Ra-01/STM32F103C8T6-LedControl) / [`CubeMX PingPong`](Ra-01/STM32F103C8T6-CubeMX-PingPong) | 与 `Ra-01/` 共用：同一份代码，只差天线形式；索引见 [`Ra-02/README.md`](Ra-02/README.md) | 435 / 434 / 470.5 / 470 MHz |

> **注意**：Ra-01H/ 下的三个 868 MHz 派生工程仍在手工验证，暂不纳入本仓库提交（目录保留在本地，验证通过后再入库）。

![PING/PONG 串口打印 —— Ra-01/STM32F103C8T6-CubeMX-PingPong](Assets/CubeMX-PingPong/pingpong-serial-log-master-slave.png)

*`Ra-01/STM32F103C8T6-CubeMX-PingPong`（CubeMX + HAL 重建版）：左主机、右从机，470 MHz 台面测试。*

> Ra-01H 的三份工程在驱动层额外补了 SX1276 的 LF/HF 前端切换与 `RegDetectOptimize`，**仅适用于 Ra-01H 硬件**。Ra-02 目录不复制代码：[`Ra-02/README.md`](Ra-02/README.md) 是进入 `Ra-01/` 工程的索引——代码只有一份，改 `Ra-01/` 即可，两个模组共用。

---

## 2. 三个模组的区别

| 项目 | Ra-01 | Ra-01H | Ra-02 |
|------|-------|--------|-------|
| 射频芯片 | SX1278 | **SX1276** | SX1278 |
| 频段 | 410 ~ 525 MHz | **803 ~ 930 MHz** | 410 ~ 525 MHz |
| 天线形式 | 通孔 / 半孔 | 半孔 / 通孔 | **IPEX 1 代座子** |
| 天线可换 | 需焊接或转接 | 需焊接或转接 | **可插拔**，换天线最方便 |
| 尺寸 | 17 × 16 × 3.2 mm | 17 × 16 × 3.2 mm | 17 × 16 × 3.2 mm |
| 参考拉距 | 2.8 km（弹簧天线） | 2.8 km（弹簧天线） | 4.0 km（吸盘天线） |

**选型一句话**：400 MHz 段选 Ra-01（要焊天线）或 Ra-02（要能换天线）；800/900 MHz 段只有 Ra-01H。Ra-01 与 Ra-02 的射频部分完全相同，**同一份 SX1278 驱动、同一套寄存器配置可以直接通用**。

---

## 3. 硬件与接口共性

三款模组都是 SX127x + 无源匹配网络的邮票孔模组，对外接口一致：

| 信号 | 说明 |
|------|------|
| 3.3V / GND | 供电 **3.3 V**，峰值发射电流约 120 mA，电源要能扛住瞬态，**严禁接 5 V** |
| NSS（CS） | SPI 片选，低有效 |
| SCK / MOSI / MISO | SPI 时钟与数据，SX127x 最高 10 MHz |
| RESET | 复位，低有效 |
| DIO0 | 常用作 TxDone / RxDone 中断 |
| DIO1 ~ DIO5 | 可映射 RxTimeout、FhssChangeChannel、CadDone 等中断 |
| ANT | 天线（Ra-01 / Ra-01H 为通孔或半孔焊盘；Ra-02 为 IPEX 座） |

- 全部为 **3.3 V 电平**，接 5 V MCU 必须做电平转换；STM32 / AI8051U / STC15 直接连即可。
- 具体引脚序号、机械尺寸、焊盘公差以各模组官网引脚图为准，**不同批次可能有调整**。
- LoRa 与 FSK 的寄存器配置差异很大（带宽、扩频因子、编码率、同步字），驱动层要分开建配置表。

---

## 4. 频段与合规提醒

| 模组 | 频段 | 常见使用频点 |
|------|------|--------------|
| Ra-01 / Ra-02 | 410 ~ 525 MHz | 433.0 / 433.92 / 470.0 / 490.0 MHz（中国 470~510 MHz 为常用 LoRa 频段） |
| Ra-01H | 803 ~ 930 MHz | 868.0 / 915.0 MHz（欧洲 868、北美 902~928） |

- 发射功率、占空比、信道必须符合当地法规（中国大陆走 SRRC，欧洲走 ETSI EN 300 220，北美走 FCC Part 15.247）。
- 拉距数据是厂商在空旷视距下的参考值，实际取决于天线高度、遮挡、速率与扩频因子，**不要当验收指标**。

---

## 5. 编译与烧录

各 MCU 工程目录内自带 README（目录结构、引脚、射频参数、编译烧录、注意事项），按那份操作即可。统一口径：

1. 目前放入的 6 个工程都是 **Keil MDK（ARM Compiler 5）工程**，Target 均为 `STM32F103C8`，预处理宏 `STM32F10X_MD, USE_STDPERIPH_DRIVER`；只装 AC6 的机器需要在 Options for Target 里切编译器。
2. 驱动代码统一放在各工程的 `radio/` 或 `SX127X/` 下，文件名固定为 `sx127x.c/.h` 或 `sx1276.c/.h`（SX1278 与 SX1276 共用同一套寄存器定义，只按频段改配置表）。
3. 预编译固件放各自的 `Objects/`，命名 `<MCU>-<模组>-<角色>.hex`；注意根 `.gitignore` 忽略 `**/Objects/` 与 `*.hex`，要入库得 `git add -f`。

---

## 6. 说明

- 本仓库不重复官网的规格书内容，参数以 [docs.ai-thinker.com](https://docs.ai-thinker.com/) 各模组页面为准。
- 天线是这类模组最容易被忽略的一环：Ra-01 / Ra-01H 焊接天线时地平面不足会直接损失几个 dB，Ra-02 用 IPEX 转接时注意馈线阻抗 50 Ω。
- 仓库内工程若标注"实测"，均指在同一块板、同一天线条件下测得的相对结果，不作为器件保证值。
