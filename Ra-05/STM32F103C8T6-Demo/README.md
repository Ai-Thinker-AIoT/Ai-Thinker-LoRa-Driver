# Ra-05 (SX1281, 2.4 GHz) on STM32F103C8T6 — Tx/Rx Example

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

Vendor demo from the Ra-05 page: `sx1281_driver_1.0.zip` (the same package also serves Ra-05U). One project, `SEND_MODE` selects transmit or receive, UART prints the IRQ callbacks.

- Module: Ra-05 (SX1281, 2400–2500 MHz, LoRa / FLRC, PCB antenna)
- MCU: STM32F103C8T6
- Project: `Project.uvprojx` (target `Target 1`, device `STM32F103C8`, output `Project`)
- UART: USART1 PA9/PA10, 115200-8-N-1
- Default radio: **2426 MHz** (the vendor macro is literally `RF_BL_ADV_CHANNEL_38`, the BLE advertising channel 38 centre), 13 dBm, BW 1600 kHz, SF10, CR 4/7

---

## 1. Why this is not retuned to 868

SX1281 only covers **2400–2500 MHz**; it has no sub-GHz band at all, so an 868 derivative would be meaningless. The "high-band → 868" rule only applies to the SX126x / LLCC68 parts that ship 800/900 MHz variants.

## 2. Layout

```
STM32F103C8T6-Demo/
├── User/            # main.c (radio init + Tx/Rx flow), main.h (channel/power/payload)
├── SX1281/          # sx1281.c/.h (command set), sx1281-hal.c/.h, radio.h
├── HW-SPL/          # hw.c, hw-spi.c, hw-uart.c, hw-gpio.c
├── Start/           # CMSIS core_cm3, startup_stm32f10x_md.s, stm32f10x.h
├── Library/         # full STM32F10x standard peripheral library
├── Boards/          # boards.h (pin macros; nucleo-l476rg.h is an unused STM32L4 leftover)
├── Project.uvprojx
└── Target 1.BAT     # vendor build script
```

## 3. Pinout (`Boards/boards.h`)

| Signal | STM32F103C8T6 | Notes |
|--------|---------------|-------|
| SCK / MISO / MOSI | PA5 / PA6 / PA7 | SPI1 |
| NSS | **PB7** | `RADIO_0_NSS`, software CS; `RADIO_1_NSS` (PB12) is for a dual-radio board and unused |
| nRESET | PB15 | active low |
| BUSY | **PB5** | wait for low before every command |
| DIO1 | **PA1** | IRQ (`RADIO_DIOx` maps here); DIO2/DIO3 on PA2/PA3, unused by this demo |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |
| ANT_SW / LED_RX / LED_TX | PB0 / PC0 / PC1 | defined but the driving code is commented out in `hw-gpio.c` |

> BUSY is on **PB5** and DIO1 on **PA1**, unlike the Ra-01S / Ra-01SC family (BUSY PA0, DIO1 PB1). Do not copy wiring across.

## 4. Default radio settings (`User/main.h`, `main.c`)

| Parameter | Value |
|-----------|-------|
| Channel | 2426 MHz (`RF_FREQUENCY` = `RF_BL_ADV_CHANNEL_38`) |
| TX power | 13 dBm (`TX_OUTPUT_POWER`; the SX1281 datasheet tops out at +12.5 dBm, so 13 is one step over — see the datasheet) |
| Bandwidth | 1600 kHz (`LORA_BW_1600`) |
| Spreading factor | SF10 |
| Coding rate | 4/7 |
| Preamble | 20 symbols |
| Payload | 20 bytes (`BUFFER_SIZE`), first frame `"SendTest_1"` |
| Timeouts | TX 10000 ms / RX 1000 ms, 1 ms tick |
| Regulator | `USE_DCDC` |

## 5. How it runs

- `SEND_MODE 1` (default): `Radio.SendPayload()` sends 20 bytes; on every `OnTxDone` it re-sends 5 bytes `"12345"`; `OnTxTimeout` re-sends too.
- `SEND_MODE 0`: `Radio.SetRx()`, `OnRxDone` prints `Order number: n` and counts up.
- The UART first prints a banner ("SX1281 LoRa_RX", build time, chip firmware version from `GetFirmwareVersion()`).
- The main loop polls: `while(!Radio.GetIrqStatus()) Delay_ms(1);` then `SX1281ProcessIrqs()`.

## 6. Build and flash

Open `Project.uvprojx`, device `STM32F103C8`, define `USE_STDPERIPH_DRIVER` (`STM32F10X_MD` comes in via the project headers), Rebuild, flash with ST-LINK, watch the UART at 115200.

> The project is an **AC5** build (`pCCUsed V5.06 update 7`). Only AC6 is installed here, so **no rebuild was made**. With `arm-none-eabi-gcc -fsyntax-only`, `main.c`, `sx1281-hal.c`, `hw.c` and `hw-spi.c` pass; two vendor-side constructs are warnings under AC5 but errors under GCC:
>
> 1. `SX1281/sx1281.c` — `#define RADIO_INIT_REGISTERS_VALUE { NULL }` (empty register table placeholder) and a similar assignment around line 294;
> 2. `HW-SPL/hw-uart.c` — calls `memset` without `#include <string.h>`.
>
> The vendor package itself ships `Project.axf` / `Project.hex`, proving AC5 compiles it fine. **Both were left untouched** to keep the vendor source intact; build the real HEX locally in Keil.

## 7. Differences from the vendor package

- Wrapped directly into `STM32F103C8T6-Demo/`, sources untouched.
- Removed the bundled `.git` (a nested repo that would corrupt the outer one), `.vscode`, `Objects/`, `Listings/`, `DebugConfig/`, `Project.uvoptx`, `Project.uvguix.*`.
- `Target 1.BAT` kept (vendor build script).
- Channel unchanged: SX1281 has no sub-GHz band; 2400–2500 MHz is its entire range.

## 8. Caveats

- **Antenna before transmit**; 2.4 GHz modules are pickier about antenna match and ground plane.
- **Do not copy Ra-01S / Ra-01SC pinouts or drivers**: SX1281 has its own command set (`SetPacketType` supports LoRa / GFSK / FLRC / BLE) and `sx1281.c` is not interchangeable with `sx126x.c` or `llcc68.c`.
- 2.4 GHz shares spectrum with Wi-Fi and BLE, so real-world range is far shorter than sub-GHz; the 1.0 km figure is a vendor line-of-sight reference.
- `Boards/nucleo-l476rg.h` and `HW-SPL/stm32l4xx_it.c` are leftovers from an STM32L4 project, not referenced by the build — keep them only for comparison, never include them.
- 13 dBm exceeds the SX1281 datasheet maximum of 12.5 dBm; drop to ≤12.5 dBm for long-term use.
