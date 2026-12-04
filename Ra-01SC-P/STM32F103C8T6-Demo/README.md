# Ra-01SC-P (LLCC68 + external PA, 410–525 MHz) on STM32F103C8T6 — Tx/Rx Example

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

Vendor demo from the Ra-01SC-P page: `LLCC68_Ra-01SC-P_Ra-01SCH-P_Driver_V0.0.4.zip`, which covers Ra-01SC-P and Ra-01SCH-P. It is **not** the standard package (`LLCC68_Ra-01SC_Ra-01SCH_Driver_V0.0.4.zip`) and the two must not be swapped. Single project, one macro selects continuous transmit or receive.

- Module: Ra-01SC-P (LLCC68 + external PA and LNA, 410–525 MHz, high power)
- MCU: STM32F103C8T6, HSE 8 MHz → 72 MHz
- Project: `MDKProject/LLCC68STM32F103C8Demo.uvprojx`, target `LLCC68STM32F103C8Demo`, device `STM32F103C8`
- UART: USART1 PA9/PA10, 115200-8-N-1
- Default radio: 470.5 MHz, **+3 dBm at the chip (−9 to +3)**, BW 125 kHz, SF9, CR 4/5

---

## 1. Difference from the standard package

A file-by-file comparison (76 identical files) shows exactly two changes:

| File | Difference |
|------|------------|
| `HAL/project_config.h` | `LORA_TX_OUTPUT_POWER` 22 → **3** (comment: PA output −9 to 3 dBm) |
| `peripherals/radio/llcc68/radio.c` | `SetTxConfig` now starts with `if(power > 3) power = 3;` |

So the -P build drives the chip at +3 dBm and the module's PA supplies the gain, with a hard ≤3 dBm clamp in software — not a 22 dBm chip setting.

## 2. Layout

```
STM32F103C8T6-Demo/
├── USER/                       # main.c
├── HAL/                        # project_config.h, LLCC68 board, HAL_SPI/UART, delay
├── peripherals/radio/
│   ├── llcc68/                 # llcc68.c/.h + radio.c/.h
│   └── llcc68_example/{llcc68_send, llcc68_recive}
├── STM32F10x_FWLib/ CORE/
└── MDKProject/
```

> The vendor manual now lives in the repository-level [`Docs/LLCC68-STM32F103-Demo-Manual.pdf`](../../Docs/LLCC68-STM32F103-Demo-Manual.pdf) — Ra-01SC and Ra-01SCH packages ship the identical file.

## 3. Pinout and default settings

| Signal | STM32F103C8T6 |
|--------|---------------|
| NSS / SCK / MISO / MOSI | PA4 / PA5 / PA6 / PA7 |
| nRESET | PB14 |
| BUSY | PA0 |
| DIO1 | PB1 (rising-edge IRQ) |
| LED | PA8 |
| USART1 TX / RX | PA9 / PA10, 115200-8-N-1 |

`project_config.h` also defines `RADIO_DIO0_TXEN` (PB10), `RADIO_DIO2` (PB8), `RADIO_DIO3` (PB9), `RADIO_DIO5_RXEN` (PA1), but the board init leaves them as floating inputs and nothing drives them — the -P module handles Tx/Rx switching internally.

| Macro | Value | Meaning |
|-------|-------|---------|
| `LORA_FRE` | 470500000 | channel |
| `LORA_TX_OUTPUT_POWER` | 3 | **chip-side power** (−9 to 3); do not raise |
| `LORA_BANDWIDTH` | 0 (125 kHz) | 0/1/2 |
| `LORA_SPREADING_FACTOR` | 9 | LLCC68 max is SF11 |
| `LORA_CODINGRATE` | 1 (4/5) | 1–4 |
| `LORA_PREAMBLE_LENGTH` | 8 | symbols |
| `LORA_RX_TIMEOUT_VALUE` | 5000 | ms |
| `LORA_DATA_SEND_OR_RECEIV_MODE` | 0 | 0 = receive, 1 = transmit |

## 4. How it runs

`1` continuous transmit (40-byte `"1111…"`); `0` continuous receive (`Radio.Rx(5000 ms)`, prints `size/rssi/snr` and payload). Both end in their own infinite loop.

## 5. Build and flash

Open `MDKProject/LLCC68STM32F103C8Demo.uvprojx`, device `STM32F103C8`, defines `STM32F10X_MD, USE_STDPERIPH_DRIVER`; Rebuild, flash with ST-LINK.

> AC5 project, only AC6 installed here, so **no rebuild was made**; `main.c`, `llcc68.c`, `radio.c` pass `arm-none-eabi-gcc -fsyntax-only`. Build the HEX locally.

## 6. Differences from the vendor package

- Wrapped into `STM32F103C8T6-Demo/`, sources untouched; J-Link log and `JLinkSettings.ini` removed; manual moved to `Docs/LLCC68-STM32F103-Demo-Manual.pdf`.
- The 868 MHz build is at [`../Ra-01SCH-P/STM32F103C8T6-Demo/`](../Ra-01SCH-P/STM32F103C8T6-Demo/README.md).

## 7. Caveats

- **Antenna before transmit** — a -P PA is easy to destroy on an open load.
- Size the supply for the high-power peak; current and dBm figures come from the datasheet, not from this repo.
- **Do not import the standard package's 22 dBm setting** — the ≤3 dBm clamp in `SetTxConfig` exists precisely to protect the PA; deleting it will overdrive the external stage.
- 470–510 MHz carries Chinese power and duty-cycle limits; high-power hardware needs derating.
- LLCC68 drivers are not interchangeable with SX126x; `recive` is the vendor's spelling.
