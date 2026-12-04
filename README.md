<div align="center">

# Ai-Thinker LoRa Series Driver

</div>

[![Chinese](https://img.shields.io/badge/中文-README-green)](README.zh-CN.md)

**LoRa Series Driver** (repository `Ai-Thinker-LoRa-Driver`) —— driver and example firmware for Ai-Thinker LoRa modules. This document is organized by **radio chip**: SX127x, SX126x, LLCC68 and SX1281, 14 modules in total. Sub-GHz and 2.4 GHz live in one repository.

> Datasheets, pinouts and certification files are on the official pages. This repository only holds drivers and example firmware; hardware parameters follow the official documentation. Vendor manuals are in [`Docs/`](Docs/): the RA0102 UART demo, the SX127x driver manual, and the SX126x / LLCC68 UART demos.

---

## 1. SX127x series

> Modules: [Ra-01](https://docs.ai-thinker.com/ra-01/) · [Ra-01H](https://docs.ai-thinker.com/ra-01h/) · [Ra-02](https://docs.ai-thinker.com/ra-02/)

Three modules on two radios: **Ra-01** and **Ra-02** use **SX1278** (410 – 525 MHz), **Ra-01H** uses **SX1276** (803 – 930 MHz); all support LoRa / (G)FSK / OOK. Ra-01 and Ra-02 share the same radio section, so one SX1278 driver and one register table serve both.

### 1.1 Modules

| Module | Folder | Radio | Frequency | Size (mm) | Antenna | Reference range |
|--------|--------|-------|-----------|-----------|---------|-----------------|
| Ra-01 | [`Ra-01/`](Ra-01/) | SX1278 | 410 – 525 MHz | 17 × 16 × 3.2 | through-hole / half-hole | 2.8 km (spring) |
| Ra-01H | [`Ra-01H/`](Ra-01H/) | SX1276 | 803 – 930 MHz | 17 × 16 × 3.2 | half-hole / through-hole | 2.8 km (spring) |
| Ra-02 | [`Ra-02/`](Ra-02/) | SX1278 | 410 – 525 MHz | 17 × 16 × 3.2 | IPEX gen-1 connector | 4.0 km (suction cup) |

### 1.2 Projects

| Module | Folder | MCU | Content | Frequency |
|--------|--------|-----|---------|-----------|
| Ra-01 | [`Ra-01/STM32F103C8T6-Demo`](Ra-01/STM32F103C8T6-Demo/) | STM32F103C8T6 | official loradriversdk v2.0.0: UART link + TX/RX/CAD | 435 MHz |
| Ra-01 | [`Ra-01/STM32F103C8T6-PingPong`](Ra-01/STM32F103C8T6-PingPong/) | STM32F103C8T6 | official sx127xdriver v1.0.0: PING/PONG auto master/slave | 434 MHz |
| Ra-01 | [`Ra-01/STM32F103C8T6-LedControl`](Ra-01/STM32F103C8T6-LedControl/) | STM32F103C8T6 | official sx127xled point-to-point control (vendor HEX kept) | 470.5 MHz |
| Ra-01 | [`Ra-01/STM32F103C8T6-CubeMX-PingPong`](Ra-01/STM32F103C8T6-CubeMX-PingPong/) | STM32F103C8T6 | CubeMX + HAL rebuild; the setup is documented in its README | 470 MHz |
| Ra-02 | [`Ra-02/`](Ra-02/) | — | index: shares the four `Ra-01/` projects (antenna only differs) | 435 / 434 / 470.5 / 470 MHz |

> `Ra-02/` does not duplicate code: the projects exist only under `Ra-01/`, so one edit covers both modules.

![PING/PONG serial log — Ra-01/STM32F103C8T6-CubeMX-PingPong](Assets/CubeMX-PingPong/pingpong-serial-log-master-slave.png)

*`Ra-01/STM32F103C8T6-CubeMX-PingPong` (SX1278, 470 MHz): master left, slave right.*

### 1.3 Selection and caveats

- For 400 MHz pick Ra-01 (solder antenna) or Ra-02 (replaceable antenna); for 800/900 MHz only Ra-01H fits.
- The Ra-01H 868 MHz builds add SX1276 LF/HF front-end selection and `RegDetectOptimize`; they are **specific to Ra-01H hardware** and must not be flashed onto Ra-01 / Ra-02.

---

## 2. SX126x series

> Modules: [Ra-01S](https://docs.ai-thinker.com/ra-01s/) · [Ra-01S-P](https://docs.ai-thinker.com/ra-01s-p/) · [Ra-01SH](https://docs.ai-thinker.com/ra-01sh/) · [Ra-01SH-P](https://docs.ai-thinker.com/ra-01sh-p/)

Four modules: **Ra-01S** uses **SX126x** (410 – 525 MHz), **Ra-01SH** uses **SX1262** (803 – 930 MHz); the `-P` suffix marks an **external-PA high-power** version. All support LoRa / (G)FSK. The standard and -P packages are **not interchangeable**: the -P package limits the chip side to -9 – +3 dBm and hard-clamps it in the driver.

### 2.1 Modules

| Module | Folder | Radio | Frequency | Power class | Size (mm) | Antenna | Reference range |
|--------|--------|-------|-----------|-------------|-----------|---------|-----------------|
| Ra-01S | [`Ra-01S/`](Ra-01S/) | SX126x | 410 – 525 MHz | standard | 17 × 16 × 3.2 | through-hole / half-hole / IPEX | 2.8 km (spring) |
| Ra-01S-P | [`Ra-01S-P/`](Ra-01S-P/) | SX126x + external PA | 410 – 525 MHz | **high power** | 17 × 16 × 3.2 | through-hole / half-hole / IPEX | **> 6.7 km** (suction cup) |
| Ra-01SH | [`Ra-01SH/`](Ra-01SH/) | SX1262 | 803 – 930 MHz | standard | 17 × 16 × 3.2 | through-hole / half-hole / IPEX | 2.8 km (spring) |
| Ra-01SH-P | [`Ra-01SH-P/`](Ra-01SH-P/) | SX1262 + external PA | 803 – 930 MHz | **high power** | 17 × 16 × 3.2 | through-hole / half-hole / IPEX | **> 10 km** (suction cup) |

### 2.2 Projects

| Module | Folder | MCU | Content | Frequency |
|--------|--------|-----|---------|-----------|
| Ra-01S | [`Ra-01S/STM32F103C8T6-Demo`](Ra-01S/STM32F103C8T6-Demo/) | STM32F103C8T6 | vendor UART demo: macro selects continuous TX / loop RX, RSSI/SNR over UART | 470.5 MHz |
| Ra-01S-P | [`Ra-01S-P/STM32F103C8T6-Demo`](Ra-01S-P/STM32F103C8T6-Demo/) | STM32F103C8T6 | -P package: chip side 3 dBm + `radio.c` clamp ≤ 3 dBm, external PA does the gain | 470.5 MHz |

### 2.3 Selection and caveats

- Use Ra-01S / Ra-01S-P for 400 MHz and Ra-01SH / Ra-01SH-P for 800/900 MHz. Go -P for range, but recalculate peak current, supply capability, thermal and duty cycle; the extra power comes from an external PA, not the chip.
- The driver must wait for **BUSY** to go low before every command, otherwise “commands occasionally do nothing”; run **`CalibrateImage`** once for the operating band before the first TX/RX, or lose more than 10 dB of sensitivity.

---

## 3. LLCC68 series

> Modules: [Ra-01SC](https://docs.ai-thinker.com/ra-01sc/) · [Ra-01SC-P](https://docs.ai-thinker.com/ra-01sc-p/) · [Ra-01SCH](https://docs.ai-thinker.com/ra-01sch/) · [Ra-01SCH-P](https://docs.ai-thinker.com/ra-01sch-p/) · [Ra-03SCH](https://docs.ai-thinker.com/ra-03sch/)

Five modules on **LLCC68** (a cost-reduced SX1262, **LoRa only**), with a command set close to SX126x. `-P` is the external-PA high-power version; **Ra-03SCH** is the smaller, thinner 900 MHz variant (19.4 × 18.4 × 2.6 mm, half-hole / through-hole antenna only).

### 3.1 Modules

| Module | Folder | Radio | Frequency | Power class | Size (mm) | Antenna | Reference range |
|--------|--------|-------|-----------|-------------|-----------|---------|-----------------|
| Ra-01SC | [`Ra-01SC/`](Ra-01SC/) | LLCC68 | 410 – 525 MHz | standard | 17 × 16 × 3.2 | through-hole / half-hole / IPEX | 4.7 km (suction cup) |
| Ra-01SC-P | [`Ra-01SC-P/`](Ra-01SC-P/) | LLCC68 + external PA | 410 – 525 MHz | **high power** | 17 × 16 × 3.2 | through-hole / half-hole / IPEX | **> 6.7 km** (suction cup) |
| Ra-01SCH | [`Ra-01SCH/`](Ra-01SCH/) | LLCC68 | 803 – 930 MHz | standard | 17 × 16 × 3.2 | IPEX / half-hole / through-hole | 4.7 km (suction cup) |
| Ra-01SCH-P | [`Ra-01SCH-P/`](Ra-01SCH-P/) | LLCC68 + external PA | 803 – 930 MHz | **high power** | 17 × 16 × 3.2 | through-hole / half-hole / IPEX | **> 10 km** (suction cup) |
| Ra-03SCH | [`Ra-03SCH/`](Ra-03SCH/) | LLCC68 | 803 – 930 MHz | standard | **19.4 × 18.4 × 2.6** | half-hole / through-hole | 5.1 km (suction cup) |

### 3.2 Projects

| Module | Folder | MCU | Content | Frequency |
|--------|--------|-----|---------|-----------|
| Ra-01SC | [`Ra-01SC/STM32F103C8T6-Demo`](Ra-01SC/STM32F103C8T6-Demo/) | STM32F103C8T6 | LLCC68 UART demo: macro selects continuous TX / loop RX | 470.5 MHz |
| Ra-01SC | [`Ra-01SC/STM32F103C8T6-CubeMX-PingPong`](Ra-01SC/STM32F103C8T6-CubeMX-PingPong/) | STM32F103C8T6 | CubeMX + HAL rebuild of the same TX/RX case | 470.5 MHz |
| Ra-01SC-P | [`Ra-01SC-P/STM32F103C8T6-Demo`](Ra-01SC-P/STM32F103C8T6-Demo/) | STM32F103C8T6 | -P package (chip side -9 to +3 dBm), external PA does the gain | 470.5 MHz |

![TX/RX serial log — Ra-01SC/STM32F103C8T6-CubeMX-PingPong](Assets/CubeMX-PingPong/txrx-serial-log.png)

*`Ra-01SC/STM32F103C8T6-CubeMX-PingPong` (LLCC68, 470.5 MHz): transmitter left, receiver right.*

### 3.3 Selection and caveats

- Use Ra-01SC / Ra-01SC-P for 400 MHz and Ra-01SCH / Ra-01SCH-P for 800/900 MHz; pick Ra-03SCH for a smaller, thinner 900 MHz module without IPEX.
- Do not call `SetPacketType(FSK)` (unsupported, may hang on BUSY); `CalibrateImage` must use the band of the specific module (400 MHz vs 900 MHz); `SetPaConfig`'s `deviceSel` differs from SX1262 — a wrong value means no output at all.

---

## 4. SX1281 series

> Modules: [Ra-05](https://docs.ai-thinker.com/ra-05/) · [Ra-05U](https://docs.ai-thinker.com/ra-05u/)

Two **2.4 GHz** modules on **SX1281** (2400 – 2500 MHz), supporting LoRa and FLRC. **Ra-05** has a PCB antenna (24 × 15 × 3.1 mm); **Ra-05U** has an IPEX gen-1 connector (17.8 × 15 × 3.1 mm) and reaches about 1.0 km line-of-sight with a rod antenna.

### 4.1 Modules

| Module | Folder | Radio | Frequency | Size (mm) | Antenna | Reference range |
|--------|--------|-------|-----------|-----------|---------|-----------------|
| Ra-05 | [`Ra-05/`](Ra-05/) | SX1281 | 2400 – 2500 MHz | **24 × 15 × 3.1** | PCB antenna | depends on board |
| Ra-05U | [`Ra-05U/`](Ra-05U/) | SX1281 | 2400 – 2500 MHz | **17.8 × 15 × 3.1** | IPEX gen-1 connector | 1.0 km (rod antenna) |

### 4.2 Projects

| Module | Folder | MCU | Content | Frequency |
|--------|--------|-----|---------|-----------|
| Ra-05 | [`Ra-05/STM32F103C8T6-Demo`](Ra-05/STM32F103C8T6-Demo/) | STM32F103C8T6 | vendor SX1281 demo: SEND_MODE selects TX / RX, IRQ events over UART | 2426 MHz |
| Ra-05 | [`Ra-05/AI8051U-Demo`](Ra-05/AI8051U-Demo/) | AI8051U | 8051 port: Keil C51, SPI1 + T0 delay, UART1 self-test and heartbeat | 2426 MHz |
| Ra-05U | [`Ra-05U/`](Ra-05U/) | — | index: shares the two `Ra-05/` projects (antenna only differs) | 2426 MHz |

![TX/RX serial log — Ra-05/AI8051U-Demo](Assets/AI8051U-Demo/txrx-serial-log.png)

*`Ra-05/AI8051U-Demo` (SX1281 on AI8051U, 9600 baud): TX left, RX right, 2426 MHz at bench distance.*

### 4.3 Selection and caveats

- Pick Ra-05 for a no-soldering, compact, low-cost design (PCB antenna ready to use); pick Ra-05U for antenna swaps, antenna comparison or range tests. The code is identical — edit `Ra-05/` once and both modules follow.
- The 2.4 GHz link budget is much worse than Sub-1G; plan for the 1 km class, not the 2.8 km of 433 MHz. The SX1281 internal PA tops out around +13 dBm.
- `sx126x.c` cannot be renamed into `sx128x.c` (opcodes differ); LoRa needs LDRO at BW 203/406 kHz with large SF; FLRC uses completely different `SetPacketParams` fields.

---

## 5. Driver differences across the four supported radios

| Item | SX127x (Ra-01 series) | SX126x (Ra-01S series) | LLCC68 (Ra-01SC series) | SX1281 (Ra-05 series) |
|------|------------------------|------------------------|--------------------------|------------------------|
| SPI style | register access (`RegAddr + R/W`) | **command based** (opcode + params + buffer) | same as SX126x | command based, **opcodes differ from SX126x** |
| Handshake | none | **BUSY**: wait for low before every command | same as SX126x | same as SX126x |
| Interrupts | DIO0 – DIO5 mapping | **single DIO1**, events via `SetDioIrqParams` | same as SX126x | single DIO1 |
| Crystal | external 32 MHz | usually **TCXO**, powered via `SetDio3AsTcxoCtrl` | same as SX126x | TCXO (DIO3) |
| Regulator | LDO | `SetRegulatorMode`, LDO / DC-DC | same as SX126x | LDO / DC-DC |
| Power | `RegPaConfig` + `RegPaDac` | `SetPaConfig` + `SetTxParams` (+22 dBm) | same as SX126x, **mind `deviceSel`** | `SetTxParams` (~ +13 dBm) |
| Calibration | none | **`CalibrateImage`** once per band | same as SX126x, band-specific | **`CalibrateImage`** for 2.4 GHz |
| Modulation | LoRa / (G)FSK / OOK | LoRa / (G)FSK | **LoRa only** | LoRa / FLRC (no plain GFSK long-packet mode) |

---

## 6. Common hardware interface

| Signal | Notes |
|--------|-------|
| 3.3V / GND | **3.3 V only**, never 5 V; standard modules draw ~120 mA peak in TX, **-P versions need headroom for the external PA (1 A class recommended)** |
| NSS (CS) | SPI chip select, active low |
| SCK / MOSI / MISO | SPI mode 0; SX127x up to 10 MHz, SX126x up to 16 MHz |
| BUSY | output from SX126x / LLCC68 / SX1281, high means busy; SX127x has no such signal |
| RESET | active low |
| DIO0 | on SX127x usually TxDone / RxDone |
| DIO1 | interrupt output on SX126x / LLCC68 / SX1281 (TxDone / RxDone / Timeout / CadDone, etc.) |
| DIO2 / DIO3 | TX/RX switch or TCXO supply on some modules; check the official pinout |
| ANT | through-hole / half-hole pad, or IPEX gen-1 connector; Ra-05 uses a PCB antenna |

- All signals are 3.3 V; level shifting is required when driven by 5 V MCUs.
- Pin numbering, mechanical dimensions and pad tolerances follow each module's official pinout drawing; they may change between batches.

---

## 7. Bands and compliance

| Series | Modules | Band | Typical channels |
|--------|---------|------|------------------|
| SX127x | Ra-01 / Ra-02 | 410 – 525 MHz | 433.0 / 433.92 / 470.0 / 490.0 MHz |
| SX127x | Ra-01H | 803 – 930 MHz | 868.0 / 915.0 MHz |
| SX126x | Ra-01S / Ra-01S-P | 410 – 525 MHz | 433.0 / 433.92 / 470.0 / 490.0 MHz |
| SX126x | Ra-01SH / Ra-01SH-P | 803 – 930 MHz | 868.0 / 915.0 MHz |
| LLCC68 | Ra-01SC / Ra-01SC-P | 410 – 525 MHz | 433.0 / 433.92 / 470.0 / 490.0 MHz |
| LLCC68 | Ra-01SCH / Ra-01SCH-P / Ra-03SCH | 803 – 930 MHz | 868.0 / 915.0 MHz |
| SX1281 | Ra-05 / Ra-05U | 2400 – 2500 MHz | 2426 MHz (examples) |

- Output power, duty cycle and channel must comply with local regulations (SRRC in China, ETSI EN 300 220 in the EU, FCC Part 15.247 in the US).
- **-P versions deserve extra care**: the higher the output, the easier it is to exceed local ERP/EIRP limits (EU 868 is typically 14 dBm ERP with ≤ 1% duty cycle).
- 2.4 GHz is a micro-power short-range band in China with explicit power and antenna-gain limits; check before certification.
- Range figures are vendor line-of-sight references; real range depends on antenna height, obstructions, data rate and spreading factor. **Do not use them as acceptance criteria.**

---

## 8. Build and flash

Each project carries its own README (layout, pins, radio settings, build, flashing, caveats). Repository-wide conventions:

1. STM32F103C8T6 standard-peripheral-library projects use **Keil MDK / ARM Compiler 5**, Target `STM32F103C8`, defines `STM32F10X_MD, USE_STDPERIPH_DRIVER`; CubeMX projects use the HAL library; `AI8051U-Demo` is a Keil C51 project. Machines with only AC6 must switch the compiler in Options for Target.
2. Drivers live under each project's `radio/`, `SX127X/` or `SX1281/`, named `sx127x.c/.h`, `sx1276.c/.h`, `sx126x.c/.h`, `llcc68.c/.h` or `sx1281.c/.h` according to the series.
3. Prebuilt images go to each project's `Objects/`, named `<MCU>-<module>-<role>.hex`. The root `.gitignore` excludes `**/Objects/` and `*.hex`, so committing them needs `git add -f`.

---

## 9. Notes

- Hardware specifications are not duplicated here; see [docs.ai-thinker.com](https://docs.ai-thinker.com/) for the authoritative pages.
- Antennas matter more than register settings: insufficient ground plane on Ra-01 / Ra-01H soldered antennas easily costs several dB; IPEX pigtails on Ra-02 / Ra-05U must stay 50 Ω; the Ra-05 PCB antenna can lose 10 dB inside a metal enclosure.
- High-power modules are not a “minor detail”: the PA and matching network heat up during continuous TX, and a poor VSWR turns directly into temperature rise and efficiency loss.
- Any “measured” figure in this repository is a relative result on one board with one antenna, not a guaranteed device value.
