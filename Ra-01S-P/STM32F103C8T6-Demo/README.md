# Ra-01S-P (SX126x + external PA, 410–525 MHz) on STM32F103C8T6 — Tx/Rx Example

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

Vendor demo from the Ra-01S-P page, package `sx126x_Ra-01S-P_Ra-01SH-P_Driver_V0.0.4.zip` — note this is **not** the standard package (`sx126x_Ra-01S_Ra-01SH_Driver_V0.0.4.zip`); the two differ in how transmit power is expressed and must not be swapped. Same single-project layout: one macro selects continuous transmit or continuous receive.

- Module: Ra-01S-P (SX126x + external PA and LNA, 410–525 MHz, rated +29 dBm)
- MCU: STM32F103C8T6, HSE 8 MHz → 72 MHz
- Project: `MDKProject/SX126xSTM32F103C8Demo.uvprojx`, target `SX126xSTM32F103C8Demo`, device `STM32F103C8`
- UART: USART1 PA9/PA10, 115200-8-N-1
- Default radio: 470.5 MHz, **+3 dBm at the chip (−9 to +3 dBm range)**, BW 125 kHz, SF9, CR 4/5

---

## 1. What actually differs from the standard package

A full file-by-file comparison shows 76 identical files and only two changes:

| File | Difference |
|------|------------|
| `HAL/project_config.h` | `LORA_TX_OUTPUT_POWER` 22 → **3** (comment: PA output −9 to 3 dBm) |
| `peripherals/radio/sx126x/radio.c` | `SetTxPower` gained `if(power > 3) power = 3;` |

In other words: the -P build does **not** drive the chip at 22 dBm; it feeds the module's external PA with +3 dBm and lets the PA reach +29 dBm. Copying the standard 22 dBm setting onto a -P board will damage the PA front end.

## 2. Layout

```
STM32F103C8T6-Demo/
├── USER/                      # main.c: init, then send/recv demo by macro
├── HAL/
│   ├── project_config.h
│   ├── SX126xSTM32F103-board.c/.h
│   └── HAL_uart.c / delay/
├── peripherals/radio/
│   ├── radio.c / radio.h      # the -P clamp lives here
│   ├── sx126x.c / sx126x.h
│   └── sx126x_example/{sx126x_send, sx126x_recive}
├── STM32F10x_FWLib/ CORE/
└── MDKProject/
```

> The vendor manual now lives in the repository-level [`Docs/SX126x-STM32F103-Demo-Manual.pdf`](../../Docs/SX126x-STM32F103-Demo-Manual.pdf) — Ra-01S and Ra-01SH packages ship the identical file.

## 3. Pinout (source of truth: `HAL/project_config.h`)

| Signal | STM32F103C8T6 | Notes |
|--------|---------------|-------|
| NSS / SCK / MISO / MOSI | PA4 / PA5 / PA6 / PA7 | SPI1, software CS |
| nRESET | PB14 | active low |
| BUSY | PA0 | must go low before every command |
| DIO1 | PB1 | Tx/Rx done and timeout, rising edge |
| LED | PA8 | event indicator |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

`USER/main.c` still shows an old wiring comment ("RESET PB1 / DIO1 PB11"); the config header is authoritative.

`project_config.h` also defines `RADIO_DIO0_TXEN` (PB10), `RADIO_DIO2` (PB8), `RADIO_DIO3` (PB9) and `RADIO_DIO5_RXEN` (PA1), but `SX126xIoInit()` leaves them as **floating inputs** and nothing drives them — the -P module switches its PA internally (`radio.c` enables DIO2 as RF switch via `SX126xSetDio2AsRfSwitchCtrl(true)`), so the host does not toggle TXEN/RXEN.

## 4. Default radio settings

| Macro | Value | Meaning |
|-------|-------|---------|
| `LORA_FRE` | 470500000 (470.5 MHz) | channel |
| `LORA_TX_OUTPUT_POWER` | 3 | **chip-side power**; the -P scale is −9 to 3 |
| `LORA_BANDWIDTH` | 0 (125 kHz) | 0/1/2 = 125/250/500 kHz |
| `LORA_SPREADING_FACTOR` | 9 | 7–12 |
| `LORA_CODINGRATE` | 1 (4/5) | 1–4 |
| `LORA_PREAMBLE_LENGTH` | 8 | symbols |
| `LORA_RX_TIMEOUT_VALUE` | 5000 | ms |
| `LORA_DATA_SEND_OR_RECEIV_MODE` | 0 | 0 = receive, 1 = transmit |

## 5. How it runs

`1` → `ExampleSX126xSendDemo()`: sends a fixed 40-byte `"1111…"`, then re-arms on every `TxDone` (only the 100 ms LED blink in between).
`0` → `ExampleSX126xReciveDemo()`: `Radio.Rx(5000 ms)`, prints `size/rssi/snr/payload`, re-enters receive on timeout or error.
Both end in their own infinite loop, one mode per build. The UART prints the banner, OCP register value and the full frequency/power/BW/SF/CR/preamble set.

## 6. Build and flash

Open `MDKProject/SX126xSTM32F103C8Demo.uvprojx`, device `STM32F103C8`, defines `STM32F10X_MD, USE_STDPERIPH_DRIVER`, HEX enabled; Rebuild, flash with ST-LINK, verify the 115200 UART output.

> AC5 project (`pCCUsed V5.06`) while only AC6 is installed here, so **no rebuild was made**; `main.c`, `radio.c` and `sx126x.c` all pass `arm-none-eabi-gcc -fsyntax-only`. Build the real HEX locally.

## 7. Caveats

- **Antenna first, always** — a -P PA dislikes open or mismatched loads even more than the chip PA.
- Budget the supply for the -P peak (TX current in the hundreds of mA, see the datasheet); size the 3.3 V trace, decoupling and LDO accordingly.
- **Never** reuse the standard package's 22 dBm setting here; the clamp at 3 dBm in `radio.c` exists exactly to protect the PA.
- +29 dBm must be derated to meet Chinese 470–510 MHz power and duty-cycle limits and any target-market regulation; no power conversion is claimed here — the datasheet governs.
- This project is Ra-01S-P only; the 868 MHz Ra-01SH-P build is at [`../../Ra-01SH-P/STM32F103C8T6-Demo/`](../../Ra-01SH-P/STM32F103C8T6-Demo/README.md).
