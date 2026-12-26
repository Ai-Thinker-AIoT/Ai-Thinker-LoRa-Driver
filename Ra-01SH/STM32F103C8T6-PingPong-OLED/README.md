# Ra-01SH STM32F103C8T6 PingPong OLED Counter Demo

[![Chinese](https://img.shields.io/badge/中文-README-green)](README.zh-CN.md)

Bidirectional PingPong counter example with dual OLED displays for **Ra-01SH** (SX1262) on **STM32F103C8T6**, built with [TileMCU](https://tilemcu.com) and exported as Keil MDK (ARM Compiler 6) projects.

## Overview

- **Master (`STM32F103C8T6-Master-OLED`)**: Sends `"M:%d"` with its own reply count (`REP`), parses `"S:%d"` from Slave into `ACK`, increments `REP`, prints over USART1 (115200), and updates OLED (`Master` / `ACK: %d` / `REP: %d`).
- **Slave (`STM32F103C8T6-Slave-OLED`)**: Receives `"M:%d"` into `ACK`, increments its own `REP`, updates OLED (`Slave` / `ACK: %d` / `REP: %d`), prints over USART1 (115200), and replies `"S:%d"`.

## RF Parameters

| Radio | Frequency | BW | SF | CR | Power | Sync Word | Preamble | CRC |
|-------|-----------|----|----|----|-------|-----------|----------|-----|
| SX1262 | 868.0 MHz | 125 kHz | 9 | 4/5 | 22 dBm | 0x12 | 8 | On |

## Pinout (STM32F103C8T6)

| Signal | Pin | Notes |
|--------|-----|-------|
| SPI1 SCK / MISO / MOSI | PA5 / PA6 / PA7 | Radio SPI |
| Radio CS / IRQ / RST / BUSY | PA4 / PB1 / PB14 / PA0 | Ra-01SH |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 debug log |
| OLED I2C SCL / SDA (Both) | PB10 / PB11 | SSD1306 128×64, 0x3C (software I2C) |

## Test Results

![Ra-01SH PingPong OLED Hardware Setup](../../Assets/PingPong-OLED/ra-01sh-hardware.jpg)

![Ra-01SH PingPong OLED Serial Log](../../Assets/PingPong-OLED/ra-01sh-serial-log.png)
