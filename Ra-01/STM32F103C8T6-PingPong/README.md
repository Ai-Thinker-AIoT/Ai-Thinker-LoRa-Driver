# Ra-01 (SX1278, 410–525 MHz) on STM32F103C8T6 — PING/PONG Auto Exchange

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

Semtech's SX1276/127x driver package (`sx127xdriver-v1.0.0`) ported to STM32F103C8T6, running the classic PING/PONG demo: two boards power up, elect master/slave on their own and answer each other over LoRa, with UART logging. The driver layer is complete (LoRa, FSK, single-carrier, CAD), so it doubles as a base for real application logic.

- Module: Ra-01 (SX1278)
- MCU: STM32F103C8T6, HSE 8 MHz → 72 MHz
- Project: Keil MDK, `MDKProject/SX127xDriver.uvprojx`, Device `STM32F103C8`
- UART: USART1 = PA9 (TX) / PA10 (RX), 115200-8-N-1
- Default RF: 434 MHz, +20 dBm, BW 125 kHz, SF7, CR 4/5

---

## 1. Layout

```
STM32F103C8T6-PingPong/
├── USER/                      # main.c (PING/PONG state machine), IRQ handlers, system clock
├── radio/
│   ├── sx1276/                # sx1276.c/.h + register headers (Semtech original driver)
│   └── radio.h                # Radio abstraction (Init / SetChannel / Send / Rx / CAD ...)
├── HAL/                       # sx1276-board.c/.h (SPI1, RESET, DIO, ant switch), HAL_uart.c, delay
├── USMART/                    # UART command shell, lets you call functions from the terminal
├── STM32F10x_FWLib/           # StdPeriph library
├── CORE/                      # CMSIS
├── MDKProject/                # SX127xDriver.uvprojx
├── cleanTmpFile.bat           # vendor cleanup script
```

## 2. Pins

| Signal | STM32F103C8T6 | Note |
|--------|---------------|------|
| CS (NSS) | PA4 | software chip select |
| SCK | PA5 | SPI1 |
| MISO | PA6 | SPI1 |
| MOSI | PA7 | SPI1 |
| RESET | PB10 | active low |
| DIO0 | PB0 | TxDone / RxDone |
| DIO1 | PB1 | RxTimeout |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

## 3. Default radio settings

| Item | Value | Where |
|------|-------|-------|
| Frequency | 434 MHz (`434000000`) | `RF_FREQUENCY` in `USER/main.c`, selected by `USE_BAND_433` |
| Modem | LoRa (`USE_MODEM_LORA`) | same |
| Bandwidth | 125 kHz (`LORA_BANDWIDTH 0`) | same |
| Spreading factor | SF7 | `LORA_SPREADING_FACTOR` |
| Coding rate | 4/5 | `LORA_CODINGRATE 1` |
| Preamble | 8 symbols | `LORA_PREAMBLE_LENGTH` |
| Output power | +20 dBm | `TX_OUTPUT_POWER`, board wired to PA_BOOST only |
| Payload | 64 bytes (PING + counter) | `BUFFER_SIZE` |
| Rx timeout | 1000 ms | `RX_TIMEOUT_VALUE` |

Other bands are one macro away: `USE_BAND_780` / `USE_BAND_868` / `USE_BAND_915`, all with frequency constants already listed in the same file.

## 4. How it runs

1. Power two Ra-01 boards; both print `this is master` at boot (`isMaster` starts as `true`).
2. The master sends `PING…`; the slave replies `PONG`; the master sends the next PING on receipt.
3. If a "master" receives a PING first, it demotes itself (`isMaster = false`), so two boards converge into one master and one slave without manual setup.
4. USMART lets you call functions over the UART, e.g. `testFun(1,"abc")` prints the current RSSI for antenna tuning.

## 5. Build & flash

1. Open `MDKProject/SX127xDriver.uvprojx`, Target `SX127xDriver`, Device `STM32F103C8`.
2. Defines `STM32F10X_MD, USE_STDPERIPH_DRIVER`; OutputName `SX127xDriver`, HEX on.
3. Rebuild, flash with ST-LINK, watch USART1 at 115200.
4. For longer range, set `LORA_BANDWIDTH` to 2 (500 kHz) or raise SF to 9–10.

> ARM Compiler 5 (AC5) project. Machines with only AC6 must switch the target compiler in Keil.

## 6. Differences from the vendor package

- Vendor outer folder `sx127xdriver-v1.0.0/` collapsed into this folder; sources untouched.
- J-Link logs, `.vscode`, build intermediates removed.
- The vendor manual (SX127x driver, V1.0.0.0) is shared by all SX127x projects and lives in [`Docs/SX127x-Driver-Manual-V1.0.0.0.pdf`](../../Docs/SX127x-Driver-Manual-V1.0.0.0.pdf); its GBK filename was renamed, content unchanged.

## 7. Notes

- **Antenna first, then transmit**; +20 dBm goes through PA_BOOST and an open port can kill the PA.
- PING/PONG is a closed loop. Persistent `RxTIMEOUT` over distance means check antenna/power first, then lower SF/bandwidth.
- `SX1276GetPaSelect()` is hard-wired to return `PA_BOOST` because the vendor board does not break out RFO; keep that in sync if you change hardware.
