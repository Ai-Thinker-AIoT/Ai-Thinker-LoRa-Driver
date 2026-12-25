# Ra-20H STM32F103C8T6 PingPong Dual Demo

[![Chinese](https://img.shields.io/badge/中文-README-green)](README.zh-CN.md)

Basic PING/PONG bidirectional link example for **Ra-20H** (LR2021, 868 MHz) on **STM32F103C8T6**, built with [TileMCU](https://tilemcu.com) and exported as Keil MDK (ARM Compiler 6) projects.

## Overview

- **Master (`STM32F103C8T6-Master`)**: Periodically sends `"PING"`, waits for `"PONG"`, and logs TX/RX status over USART1 (115200).
- **Slave (`STM32F103C8T6-Slave`)**: Listens for `"PING"`, replies `"PONG"`, and logs TX/RX status over USART1 (115200).

## RF Parameters

| Radio | Frequency | BW | SF | CR | Power | Sync Word | Preamble | CRC |
|-------|-----------|----|----|----|-------|-----------|----------|-----|
| LR2021 | 868.0 MHz | 125 kHz | 9 | 4/5 | 22 dBm | 0x12 | 8 | On |

## Pinout (STM32F103C8T6)

| Signal | Pin | Notes |
|--------|-----|-------|
| SPI1 SCK / MISO / MOSI | PA5 / PA6 / PA7 | Radio SPI |
| Radio CS / IRQ / RST / BUSY | PA4 / PB1 / PB14 / PA0 | Ra-20H |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 debug log |

## Serial Log

![Ra-20H PingPong Dual Serial Log](../../Assets/PingPong-Dual/ra-20h-serial-log.png)