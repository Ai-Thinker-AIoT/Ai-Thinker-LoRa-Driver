# Ra-20 STM32F103C8T6 OLED Temperature & Humidity Demo

[![Chinese](https://img.shields.io/badge/中文-README-green)](README.zh-CN.md)

Wireless temperature & humidity telemetry example for **Ra-20** (LR2021) on **STM32F103C8T6**, built with [TileMCU](https://tilemcu.com) and exported as Keil MDK (ARM Compiler 6) projects.

## Overview

- **Master (STM32F103C8T6-Master-OLED)**: Requests data every 1 s, parses "T:%d,H:%d" replies, prints RX Temp / RH over USART1 (115200), and displays centered Temp & RH / Temp: %d C / RH: %d % on an SSD1306 128×64 I2C OLED.
- **Slave (STM32F103C8T6-Slave-DHT11)**: Reads a DHT11 sensor, replies "T:%d,H:%d" upon receiving "PING", and logs TX Temp / RH over USART1 (115200).

## RF Parameters

| Radio | Frequency | BW | SF | CR | Power | Sync Word | Preamble | CRC |
|-------|-----------|----|----|----|-------|-----------|----------|-----|
| LR2021 | 470.5 MHz | 125 kHz | 9 | 4/5 | 22 dBm | 0x12 | 8 | On |

## Pinout (STM32F103C8T6)

| Signal | Pin | Notes |
|--------|-----|-------|
| SPI1 SCK / MISO / MOSI | PA5 / PA6 / PA7 | Radio SPI |
| Radio CS / IRQ / RST / BUSY | PA4 / PB1 / PB14 / PA0 | Ra-20 |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 debug log |
| OLED I2C SCL / SDA (Master) | PB10 / PB11 | SSD1306 128×64, 0x3C (software I2C) |
| DHT11 DATA (Slave) | PB10 | Single-wire sensor |

## Test Results

![Ra-20 Hardware Setup](../../Assets/OLED-Temp-RH/ra-20-hardware.jpg)

![Ra-20 Serial Log](../../Assets/OLED-Temp-RH/ra-20-serial-log.png)