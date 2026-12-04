# Ra-01S (SX126x, 410–525 MHz) on STM32F103C8T6 — Tx/Rx Example

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

Vendor demo from Ai-Thinker's `sx126x_Ra-01S_Ra-01SH_Driver_V0.0.4` package. One project carries both a "continuous transmit" and a "continuous receive" example, selected by a single macro; results are printed over UART and a LED blinks on each event.

- Module: Ra-01S (SX126x, 410–525 MHz, +22 dBm)
- MCU: STM32F103C8T6, HSE 8 MHz → 72 MHz
- Project: Keil MDK, `MDKProject/SX126xSTM32F103C8Demo.uvprojx`, target `SX126xSTM32F103C8Demo`, device `STM32F103C8`
- UART: USART1 = PA9 (TX) / PA10 (RX), 115200-8-N-1
- Default radio: 470.5 MHz, +22 dBm, BW 125 kHz, SF9, CR 4/5

---

## 1. Layout

```
STM32F103C8T6-Demo/
├── USER/                      # main.c: init only, then dispatch to send/recv demo by macro
├── HAL/
│   ├── project_config.h       # every tunable parameter and pin lives here
│   ├── SX126xSTM32F103-board.c/.h  # SPI1, NSS, nRESET, BUSY, DIO1, LED board code
│   └── HAL_uart.c / delay/
├── peripherals/radio/
│   ├── radio.c / radio.h      # Radio abstraction ported from Semtech LoRaMac-node
│   ├── sx126x.c / sx126x.h    # SX126x driver (SetRfFrequency, CalibrateImage, PA config)
│   └── sx126x_example/
│       ├── sx126x_send/       # ExampleSX126xSendDemo()
│       └── sx126x_recive/     # ExampleSX126xReciveDemo()  (vendor spelling: "recive")
├── STM32F10x_FWLib/ CORE/
└── MDKProject/                # SX126xSTM32F103C8Demo.uvprojx
```

> The vendor manual now lives in the repository-level [`Docs/SX126x-STM32F103-Demo-Manual.pdf`](../../Docs/SX126x-STM32F103-Demo-Manual.pdf) — Ra-01S and Ra-01SH packages ship the identical file.

## 2. Pinout (authoritative source: `HAL/project_config.h`)

| Signal | STM32F103C8T6 | Notes |
|--------|---------------|-------|
| NSS (CS) | PA4 | software chip select |
| SCK / MISO / MOSI | PA5 / PA6 / PA7 | SPI1 |
| nRESET | PB14 | active low |
| BUSY | PA0 | SX126x BUSY, polled before every command |
| DIO1 | PB1 | Tx/Rx done and timeout interrupt |
| LED | PA8 | green, blinks 100 ms on each event |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

> The comment block at the top of `USER/main.c` still says "RESET PB1 / DIO1 PB11 / BUSY PA0" — that is stale. The code uses PB14 / PB1 / PA0 from `project_config.h`, so wire according to the table above.

## 3. Default radio settings (`HAL/project_config.h`)

| Macro | Value | Meaning |
|-------|-------|---------|
| `LORA_FRE` | 470500000 (470.5 MHz) | channel |
| `LORA_TX_OUTPUT_POWER` | 22 | SX126x chip range is 0–22 dBm (SX127x is 2–20) |
| `LORA_BANDWIDTH` | 0 (125 kHz) | 0/1/2 = 125/250/500 kHz |
| `LORA_SPREADING_FACTOR` | 9 | 7–12 |
| `LORA_CODINGRATE` | 1 (4/5) | 1–4 |
| `LORA_PREAMBLE_LENGTH` | 8 | symbols |
| `LORA_RX_TIMEOUT_VALUE` | 5000 | ms |
| `LORA_DATA_SEND_OR_RECEIV_MODE` | 0 | **0 = receive, 1 = transmit** |

## 4. How it runs

- Mode `1` → `ExampleSX126xSendDemo()`: sends a fixed 40-byte payload of `"1111…"`, then re-arms immediately on every `TxDone` (the only gap is the 100 ms LED blink), i.e. continuous transmission of the same frame.
- Mode `0` → `ExampleSX126xReciveDemo()`: enters `Radio.Rx(5000 ms)`; on success prints `size / rssi / snr / payload`, and re-enters receive on timeout or error.
- Both demos end in their own infinite loop and never return to `main`'s `while(1)`, so only one can be active per build.
- UART prints the version banner, the OCP register value and the full frequency/power/BW/SF/CR/preamble set so settings can be verified by eye.

## 5. Build and flash

1. Open `MDKProject/SX126xSTM32F103C8Demo.uvprojx` in Keil MDK; target `SX126xSTM32F103C8Demo`, device `STM32F103C8`.
2. Preprocessor defines `STM32F10X_MD, USE_STDPERIPH_DRIVER`; OutputName `SX126xSTM32F103C8Demo`, HEX generation enabled.
3. Rebuild, then flash with ST-LINK (3V3 / SWDIO / SWCLK / GND).
4. Open the UART at 115200 to confirm init and parameter prints.

> This is an ARM Compiler 5 (AC5) project (`pCCUsed V5.06`). Only AC6 is installed here, so **no rebuild was attempted**; every source was checked with arm-none-eabi-gcc `-fsyntax-only` (`radio.c`, `sx126x.c`, both examples — all clean). Produce the real HEX with a local Keil rebuild.

## 6. Differences from the vendor package

- Wrapped `sx126x_Ra-01S_Ra-01SH_Driver_V0.0.4/` into `STM32F103C8T6-Demo/`; sources untouched.
- Removed the J-Link log and `JLinkSettings.ini`; the vendor manual (GBK file name inside the zip) now lives in `Docs/SX126x-STM32F103-Demo-Manual.pdf`, content unchanged.
- The package also covers Ra-01SH; the 868 MHz derivative is at [`../Ra-01SH/STM32F103C8T6-Demo/`](../../Ra-01SH/STM32F103C8T6-Demo/README.md).

## 7. Caveats

- **Always attach an antenna before transmitting** — +22 dBm into an open PA can damage it.
- SX126x and SX127x use different PA ranges and completely different command sets; the two drivers are not interchangeable.
- `SX126xCalibrateImage()` picks the calibration band from the frequency (470.5 MHz → `0x75/0x81`), so changing the channel needs no edit there.
- BUSY is unique to SX126x; leaving it unconnected looks like "commands are accepted but nothing happens". Wire it to PA0.
- 470.5 MHz sits in China's 470–510 MHz micro-power band; the default 22 dBm is bench-only, real products must comply with local regulation.
- The vendor spelled the receive companion directory `recive` (not `receive`); renaming it would break project references, so it is left as-is.
