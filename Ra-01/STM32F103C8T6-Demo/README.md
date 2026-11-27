# Ra-01 (SX1278, 410–525 MHz) on STM32F103C8T6 — UART TX/RX Example

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

AI-Thinker's official `loradriversdk-v2.0.0`, ported to STM32F103C8T6. A slim SX127X driver plus three examples (TX / RX / CAD) with UART logging — the quickest way to verify a link.

- Module: Ra-01 (SX1278, 410–525 MHz, +20 dBm)
- MCU: STM32F103C8T6, HSE 8 MHz → PLL → 72 MHz
- Project: Keil MDK, `project/sx127xDriverSDK.uvprojx`, Device `STM32F103C8`
- UART: USART2 = PA2 (TX) / PA3 (RX), 115200-8-N-1
- Default RF: 435 MHz, +20 dBm, BW 125 kHz, SF12, CR 4/5

---

## 1. Layout

```
STM32F103C8T6-Demo/
├── main/                      # main.c, clock/startup, fputc retargeted to USART2
├── SX127X/
│   ├── HAL/                   # SPI1 / NSS / RESET / DIO board glue
│   ├── radio/                 # sx127x_driver.c/.h, sx1276-LoRa.h (registers + LoRa tables)
│   └── example/               # example_TX / example_RX / example_CAD
├── STM32F10x_FWLib/           # StdPeriph library
├── CORE/                      # CMSIS
├── project/                   # sx127xDriverSDK.uvprojx
```

## 2. Pins

| Signal | STM32F103C8T6 | Note |
|--------|---------------|------|
| NSS (CS) | PA4 | software chip select, active low |
| SCK | PA5 | SPI1, 72 MHz / 8 = 9 MHz |
| MISO | PA6 | SPI1 |
| MOSI | PA7 | SPI1 |
| RESET | PB10 | active low |
| DIO0 | PB0 | Tx/Rx done IRQ |
| DIO1 | PB1 | Rx timeout IRQ |
| DIO3 / DIO4 | PA1 / PA0 | reserved |
| USART2 TX / RX | PA2 / PA3 | 115200-8-N-1 log output |

JTAG is disabled in code (`GPIO_Remap_SWJ_JTAGDisable`), SWD stays usable for ST-LINK.

## 3. Default radio settings

| Item | Value | Where |
|------|-------|-------|
| Frequency | 435 MHz (`435000000`) | `tLoRaSettings stting` in `main/main.c` |
| Output power | +20 dBm | same |
| Bandwidth | 125 kHz (index 7) | same |
| Spreading factor | SF12 | same |
| Coding rate | 4/5 (1) | same |
| Preamble | 0x0005 | same |
| Self-test | reads `RegFrfMsb` (0x06), expects `0x6C`, else retries | `sx127xInit()` |

The struct order is `{RFFrequency, Power, SignalBw, SpreadingFactor, ErrorCoding, PreambleLength}` — edit positionally, not by guessing names.

## 4. How it runs

- `#define TEST_MOD 1` (default): standalone loop calling `exampleTx()` (send, wait 1 s, repeat).
  Swap the loop body for `exampleRx()` (continuous RX) or `exampleCAD()` (channel activity detection).
- `#define TEST_MOD 0`: master/slave mode; `IS_TX_MOD 1` = sender, `0` = receiver.
- With two boards (one TX, one RX) the UART prints `send ok` and `rx done len / payload`.

## 5. Build & flash

1. Open `project/sx127xDriverSDK.uvprojx`, Target `SX127xDriver`, Device `STM32F103C8`.
2. Preprocessor defines `STM32F10X_MD, USE_STDPERIPH_DRIVER`; OutputName `sx127xDriverSDK`, HEX generation on.
3. Rebuild, then flash with ST-LINK (3V3 / SWDIO / SWCLK / GND).
4. Open UART at 115200 — expect `version:2.0.0`, `spi init ok`, `init OK`.

> This is an ARM Compiler 5 (AC5) project. With only AC6 installed, Keil reports “Default Compiler Version 5 not available”; switch the target compiler or install AC5.

## 6. Differences from the vendor package

- Vendor tree flattened from `loradriversdk-v2.0.0/LoRaDriverSDK` into this folder; sources untouched.
- J-Link logs, `.vscode`, build intermediates removed.
- The vendor manual (RA0102 UART demo, V2.0.0) is shared by all three modules and now lives in [`Docs/RA0102-UART-Demo-Manual-V2.0.0.pdf`](../../Docs/RA0102-UART-Demo-Manual-V2.0.0.pdf); the GBK filename inside the vendor zip was renamed, content unchanged.

## 7. Notes

- **Connect the antenna before transmitting**; open-air PA operation can damage the module.
- +20 dBm is factory-set via `PA_BOOST`; below +17 dBm prefer the RFO pin for linearity.
- 435 MHz sits in the license-free 433 band, but duty-cycle/EIRP limits differ per country — check local rules before shipping a product.
- `exampleTx()` blocks while sending and `sx127xRx()` blocks with a timeout; for idle periods use `SX127xSetOpMode(LORA_OPMODE_SLEEP)`.
