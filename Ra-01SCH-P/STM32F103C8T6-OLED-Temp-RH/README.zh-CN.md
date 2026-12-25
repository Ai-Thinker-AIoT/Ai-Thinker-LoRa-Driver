# Ra-01SCH-P STM32F103C8T6 OLED 温湿度无线采集示例

[![English](https://img.shields.io/badge/English-README-blue)](README.md)

基于 **STM32F103C8T6** 与 **Ra-01SCH-P**（LLCC68 + External PA）的无线温湿度采集示例，使用 [TileMCU](https://tilemcu.com) 图形化工程生成并导出为 Keil MDK（ARM Compiler 6）工程。

## 功能说明

- **主机（STM32F103C8T6-Master-OLED）**：每隔 1 秒发送一次请求，收到从机回复的 "T:%d,H:%d" 后解析温湿度，在 SSD1306 128×64 I2C OLED 第 2/3 行居中刷新显示，同时通过 USART1（115200）打印收到的温湿度。
- **从机（STM32F103C8T6-Slave-DHT11）**：读取 DHT11 温湿度传感器，收到主机 "PING" 请求后打包 "T:%d,H:%d" 回复，同时通过 USART1（115200）打印发送的温湿度。

## 射频参数

| 射频芯片 | 中心频率 | 带宽 | SF | CR | 发射功率 | 同步字 | Preamble | CRC |
|----------|----------|------|----|----|----------|--------|----------|-----|
| LLCC68 + External PA | 868.0 MHz | 125 kHz | 9 | 4/5 | 3 dBm (chip) | 0x12 | 8 | 开启 |

## 引脚连接（STM32F103C8T6）

| 信号 | 引脚 | 说明 |
|------|------|------|
| SPI1 SCK / MISO / MOSI | PA5 / PA6 / PA7 | 射频模组 SPI |
| 模组 CS / IRQ / RST / BUSY | PA4 / PB1 / PB14 / PA0 | Ra-01SCH-P |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 调试串口 |
| OLED I2C SCL / SDA（主机） | PB10 / PB11 | SSD1306 128×64，0x3C（软件 I2C） |
| DHT11 DATA（从机） | PB10 | 单总线温湿度传感器 |

## 实测图与串口日志

![Ra-01SCH-P 实测图](../../Assets/OLED-Temp-RH/ra-01sch-p-hardware.jpg)

![Ra-01SCH-P 串口日志](../../Assets/OLED-Temp-RH/ra-01sch-p-serial-log.png)