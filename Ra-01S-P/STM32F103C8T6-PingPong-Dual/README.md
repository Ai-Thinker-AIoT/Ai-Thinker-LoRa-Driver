# Ra-01S-P STM32F103C8T6 PingPong Dual Demo

[![Chinese](https://img.shields.io/badge/中文-README-green)](README.zh-CN.md)

Basic PING/PONG bidirectional link example for **Ra-01S-P** (SX1268 + external PA) on **STM32F103C8T6**, built with [TileMCU](https://tilemcu.com) and exported as Keil MDK (ARM Compiler 6) projects.

## Overview

- **Master (`STM32F103C8T6-Master`)**: Periodically sends `"PING"`, waits for `"PONG"`, and logs TX/RX status over USART1 (115200).
- **Slave (`STM32F103C8T6-Slave`)**: Listens for `"PING"`, replies `"PONG"`, and logs TX/RX status over USART1 (115200).

## RF Parameters

| Radio | Frequency | BW | SF | CR | Power | Sync Word | Preamble | CRC |
|-------|-----------|----|----|----|-------|-----------|----------|-----|
| SX1268 + external PA | 470.5 MHz | 125 kHz | 9 | 4/5 | 3 dBm (chip side) | 0x12 | 8 | On |

## Pinout (STM32F103C8T6)

| Signal | Pin | Notes |
|--------|-----|-------|
| SPI1 SCK / MISO / MOSI | PA5 / PA6 / PA7 | Radio SPI |
| Radio CS / IRQ / RST / BUSY | PA4 / PB1 / PB14 / PA0 | Ra-01S-P |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 debug log |

## Serial Log

![Ra-01S-P PingPong Dual Serial Log](../../Assets/PingPong-Dual/ra-01s-p-serial-log.png)
