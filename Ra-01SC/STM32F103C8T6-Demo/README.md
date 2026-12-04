# Ra-01SC (LLCC68, 410–525 MHz) on STM32F103C8T6 — Tx/Rx Example

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

Vendor demo from the Ra-01SC page: `LLCC68_Ra-01SC_Ra-01SCH_Driver_V0.0.4.zip` (one package covers both Ra-01SC and Ra-01SCH). Single project with a macro switch — `LORA_DATA_SEND_OR_RECEIV_MODE` selects continuous transmit or continuous receive, with settings and results printed over UART.

- Module: Ra-01SC (LLCC68, 410–525 MHz, +22 dBm)
- MCU: STM32F103C8T6, HSE 8 MHz → 72 MHz
- Project: `MDKProject/LLCC68STM32F103C8Demo.uvprojx`, target `LLCC68STM32F103C8Demo`, device `STM32F103C8`
- UART: USART1 PA9/PA10, 115200-8-N-1
- Default radio: 470.5 MHz, +22 dBm, BW 125 kHz, SF9, CR 4/5

---

## 1. Layout

```
STM32F103C8T6-Demo/
├── USER/                       # main.c: init, then dispatch to llcc68 send/recive demo
├── HAL/
│   ├── project_config.h        # frequency/power/BW/SF/pins
│   ├── LLCC68STM32F103-board.c/.h  # SPI1, NSS, nRESET, BUSY, DIO1, LED
│   ├── HAL_SPI.c / HAL_uart.c / delay.c
├── peripherals/radio/
│   ├── llcc68/                 # llcc68.c/.h (LLCC68 command driver) + radio.c/.h
│   └── llcc68_example/
│       ├── llcc68_send/        # ExampleLLCC68SendDemo()
│       └── llcc68_recive/      # ExampleLLCC68ReciveDemo() (vendor spelling)
├── STM32F10x_FWLib/ CORE/
└── MDKProject/
```

> The vendor manual now lives in the repository-level [`Docs/LLCC68-STM32F103-Demo-Manual.pdf`](../../Docs/LLCC68-STM32F103-Demo-Manual.pdf) — Ra-01SC and Ra-01SCH packages ship the identical file.

## 2. Pinout (source of truth: `HAL/project_config.h`)

| Signal | STM32F103C8T6 | Notes |
|--------|---------------|-------|
| NSS / SCK / MISO / MOSI | PA4 / PA5 / PA6 / PA7 | SPI1, software CS |
| nRESET | PB14 | active low |
| BUSY | PA0 | wait for low before every command |
| DIO1 | PB1 | Tx/Rx done and timeout |
| LED | PA8 | event indicator |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

The comment block in `USER/main.c` ("RESET PB1 / DIO1 PB11") is stale; wire per the table.

## 3. Default radio settings

| Macro | Value | Meaning |
|-------|-------|---------|
| `LORA_FRE` | 470500000 (470.5 MHz) | channel |
| `LORA_TX_OUTPUT_POWER` | 22 | LLCC68 range 0–22 dBm (comment inherited from SX126x) |
| `LORA_BANDWIDTH` | 0 (125 kHz) | 0/1/2 = 125/250/500 kHz |
| `LORA_SPREADING_FACTOR` | 9 | **LLCC68 tops out at SF11**; the `7~12` comment is SX126x text |
| `LORA_CODINGRATE` | 1 (4/5) | 1–4 |
| `LORA_PREAMBLE_LENGTH` | 8 | symbols |
| `LORA_RX_TIMEOUT_VALUE` | 5000 | ms |
| `LORA_DATA_SEND_OR_RECEIV_MODE` | 0 | 0 = receive, 1 = transmit |

## 4. How it runs

`1` → `ExampleLLCC68SendDemo()`: sends a fixed 40-byte `"1111…"`, then re-arms on every `TxDone` (only the 100 ms LED blink between frames), i.e. continuous transmission.
`0` → `ExampleLLCC68ReciveDemo()`: `Radio.Rx(5000 ms)`, prints `size/rssi/snr/payload`, re-enters receive on timeout or error.
Both end in their own infinite loop; the UART prints the version banner, OCP register value and radio settings first.

## 5. Build and flash

Open `MDKProject/LLCC68STM32F103C8Demo.uvprojx`, device `STM32F103C8`, defines `STM32F10X_MD, USE_STDPERIPH_DRIVER`; Rebuild, flash with ST-LINK, check the 115200 UART.

> AC5 project (`pCCUsed V5.06`), only AC6 installed here, so **no rebuild was made**; `main.c`, `llcc68.c`, `radio.c` pass `arm-none-eabi-gcc -fsyntax-only` (exit 0). Build the HEX locally.

## 6. Differences from the vendor package

- Wrapped `LLCC68_Ra-01SC_Ra-01SCH_Driver_V0.0.4/` into `STM32F103C8T6-Demo/`, sources untouched.
- Removed the J-Link log and `JLinkSettings.ini`; the GBK-named manual now lives in `Docs/LLCC68-STM32F103-Demo-Manual.pdf` (content unchanged).
- The 868 MHz build is at [`../Ra-01SCH/STM32F103C8T6-Demo/`](../Ra-01SCH/STM32F103C8T6-Demo/README.md).

## 7. Caveats

- **Antenna before transmit** — +22 dBm into an open output can damage the PA stage.
- LLCC68 and SX126x share a similar command set but are not equivalent (power ceiling, SF range, supported bands); the drivers are separate and not interchangeable.
- 470–510 MHz is China's micro-power band; 22 dBm is bench-only, products must derate.
- `recive` is the vendor's spelling and part of the project references; do not rename.
