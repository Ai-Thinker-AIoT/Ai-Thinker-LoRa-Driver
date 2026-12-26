# Ra-01SH STM32F103C8T6 PingPong 双 OLED 计次示例

[![English](https://img.shields.io/badge/English-README-blue)](README.md)

基于 **STM32F103C8T6** 与 **Ra-01SH**（SX1262）的双 OLED 双向计次 PingPong 示例，使用 [TileMCU](https://tilemcu.com) 图形化工程生成并导出为 Keil MDK（ARM Compiler 6）工程。

## 功能说明

- **主机（`STM32F103C8T6-Master-OLED`）**：每隔 1 秒发送携带本机计次 `REP` 的 `"M:%d"`；收到从机回复的 `"S:%d"` 后记录到 `ACK`、本机 `REP + 1`，在 OLED 居中显示 `Master` / `ACK: %d` / `REP: %d` 并通过 USART1（115200）打印。
- **从机（`STM32F103C8T6-Slave-OLED`）**：收到主机 `"M:%d"` 后记录到 `ACK`、本机 `REP + 1`，在 OLED 居中显示 `Slave` / `ACK: %d` / `REP: %d`，通过 USART1（115200）打印并回复 `"S:%d"`。

## 射频参数

| 射频芯片 | 中心频率 | 带宽 | SF | CR | 发射功率 | 同步字 | Preamble | CRC |
|----------|----------|------|----|----|----------|--------|----------|-----|
| SX1262 | 868.0 MHz | 125 kHz | 9 | 4/5 | 22 dBm | 0x12 | 8 | 开启 |

## 引脚连接（STM32F103C8T6）

| 信号 | 引脚 | 说明 |
|------|------|------|
| SPI1 SCK / MISO / MOSI | PA5 / PA6 / PA7 | 射频模组 SPI |
| 模组 CS / IRQ / RST / BUSY | PA4 / PB1 / PB14 / PA0 | Ra-01SH |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 调试串口 |
| OLED I2C SCL / SDA（主从机） | PB10 / PB11 | SSD1306 128×64，0x3C（软件 I2C） |

## 实测图与串口日志

![Ra-01SH PingPong OLED 实测图](../../Assets/PingPong-OLED/ra-01sh-hardware.jpg)

![Ra-01SH PingPong OLED 串口日志](../../Assets/PingPong-OLED/ra-01sh-serial-log.png)
