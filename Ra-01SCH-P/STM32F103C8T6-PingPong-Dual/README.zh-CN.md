# Ra-01SCH-P STM32F103C8T6 PingPong 双机互通示例

[![English](https://img.shields.io/badge/English-README-blue)](README.md)

基于 **STM32F103C8T6** 与 **Ra-01SCH-P**（LLCC68 + 外置 PA）的基础 PING/PONG 双机互通示例，使用 [TileMCU](https://tilemcu.com) 图形化工程生成并导出为 Keil MDK（ARM Compiler 6）工程。

## 功能说明

- **主机（`STM32F103C8T6-Master`）**：周期发送 `"PING"` 并等待 `"PONG"`，通过 USART1（115200）打印收发状态。
- **从机（`STM32F103C8T6-Slave`）**：持续监听 `"PING"`，收到后回复 `"PONG"`，并通过 USART1（115200）打印收发状态。

## 射频参数

| 射频芯片 | 中心频率 | 带宽 | SF | CR | 发射功率 | 同步字 | Preamble | CRC |
|----------|----------|------|----|----|----------|--------|----------|-----|
| LLCC68 + 外置 PA | 868.0 MHz | 125 kHz | 9 | 4/5 | 3 dBm（芯片侧） | 0x12 | 8 | 开启 |

## 引脚连接（STM32F103C8T6）

| 信号 | 引脚 | 说明 |
|------|------|------|
| SPI1 SCK / MISO / MOSI | PA5 / PA6 / PA7 | 射频模组 SPI |
| 模组 CS / IRQ / RST / BUSY | PA4 / PB1 / PB14 / PA0 | Ra-01SCH-P |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 调试串口 |

## 串口日志

![Ra-01SCH-P PingPong Dual 串口日志](../../Assets/PingPong-Dual/ra-01sch-p-serial-log.png)
