# Ra-01 (SX1278, 410–525 MHz) on STM32F103C8T6 — Point-to-Point LED Control

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

AI-Thinker's sx127x point-to-point LED demo: one board toggles its on-board LED (PA8) whenever a LoRa frame arrives, the other keeps sending. A vendor-prebuilt HEX is included so you can verify hardware before setting up a toolchain.

- Module: Ra-01 (SX1278)
- MCU: STM32F103C8T6, HSE 8 MHz → 72 MHz
- Project: Keil MDK, `MDKProject/SX127xDriver.uvprojx`, Device `STM32F103C8`
- UART: USART1 = PA9 (TX) / PA10 (RX), 115200-8-N-1
- Default RF: 470.5 MHz (the `USE_BAND_433` branch actually carries the CN470 frequency), +20 dBm, BW 125 kHz, SF9, CR 4/5

---

## 1. Layout

```
STM32F103C8T6-LedControl/
├── USER/                      # main.c (LED control + state machine), IRQ handlers, clock
├── radio/sx1276/              # Semtech SX1276 driver
├── radio/radio.h              # Radio abstraction
├── HAL/                       # sx1276-board.c/.h (RESET on PB14 here), HAL_uart.c, delay
├── USMART/                    # UART command shell
├── STM32F10x_FWLib/           # StdPeriph library
├── CORE/                      # CMSIS
├── MDKProject/
│   ├── SX127xDriver.uvprojx
│   └── Objects/               # vendor prebuilt SX127xDriver.hex (64 KB, 470.5 MHz build)
├── cleanTmpFile.bat
```

## 2. Pins

| Signal | STM32F103C8T6 | Note |
|--------|---------------|------|
| CS (NSS) | PA4 | software chip select |
| SCK | PA5 | SPI1 |
| MISO | PA6 | SPI1 |
| MOSI | PA7 | SPI1 |
| RESET | **PB14** | active low (differs from PB10 in the PingPong example) |
| DIO0 | PB0 | TxDone / RxDone |
| DIO1 | PB1 | RxTimeout |
| LED | PA8 | on-board LED, push-pull |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |

## 3. Default radio settings

| Item | Value | Where |
|------|-------|-------|
| Frequency | 470.5 MHz (`470500000`) | `RF_FREQUENCY` in `USER/main.c` |
| Modem | LoRa | `USE_MODEM_LORA` |
| Bandwidth | 125 kHz | `LORA_BANDWIDTH 0` |
| Spreading factor | SF9 | `LORA_SPREADING_FACTOR 9` |
| Coding rate | 4/5 | `LORA_CODINGRATE 1` |
| Preamble | 8 symbols | `LORA_PREAMBLE_LENGTH` |
| Output power | +20 dBm | `TX_OUTPUT_POWER` |
| Rx timeout | 5000 ms | `RX_TIMEOUT_VALUE` |
| Payload | 64 bytes | `BUFFER_SIZE` |

## 4. How it runs

- `bool isMaster` in `main()` picks the role: `true` (default) = sender, `false` = receiver.
- The sender loads `Buffer` with `"hello"`, sends one frame, then runs the state machine. On every received frame the receiver prints `RxDone / rssi / snr / size / data` and toggles PA8 once.
- The state machine cycles `LOWPOWER → RX → TX`, calling `Radio.Sleep()` between operations, printing `TxDone` / `RxDone` / `RxTIMEOUT` / `RX_ERROR`.

## 5. Build & flash

1. Open `MDKProject/SX127xDriver.uvprojx`, Target `SX127xDriver`, Device `STM32F103C8`.
2. Defines `STM32F10X_MD, USE_STDPERIPH_DRIVER`, OutputName `SX127xDriver`, HEX on.
3. To check hardware first, flash `MDKProject/Objects/SX127xDriver.hex` as shipped (vendor 470.5 MHz build, not recompiled here).
4. A rebuild overwrites that same file in `Objects/` — after which it is no longer the vendor binary.
5. The root `.gitignore` excludes `**/Objects/` and `*.hex`; committing this vendor HEX needs `git add -f`.

> ARM Compiler 5 (AC5) project; switch the target compiler if only AC6 is installed.

## 6. Differences from the vendor package

- The zip content sits directly at this folder level, no extra nesting; sources untouched.
- J-Link logs, `.vscode`, GUI layout file removed; the vendor HEX in `Objects/` kept.
- The vendor manual (SX127x driver, V1.0.0.0) is shared by all SX127x projects and lives in [`Docs/SX127x-Driver-Manual-V1.0.0.0.pdf`](../../Docs/SX127x-Driver-Manual-V1.0.0.0.pdf); its GBK filename was renamed, content unchanged.

## 7. Notes

- **Antenna before transmit**; an open PA port at +20 dBm can damage the module.
- 470.5 MHz lies in China's 470–510 MHz short-range band with legal power/duty-cycle limits; the +20 dBm default here is for bench range testing only.
- LED polarity follows the board: `led_set_level(1)` drives PA8 high, so on/off depends on whether the LED is active-high — confirm on your own board.
- This project resets the radio on PB14; do not copy the PB10 wiring from the PingPong example.
