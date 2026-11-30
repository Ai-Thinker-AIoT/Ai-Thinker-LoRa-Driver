<div align="center">

# Ai-Thinker Ra-01 Series Driver

</div>

[![Chinese](https://img.shields.io/badge/中文-README-green)](README.zh-CN.md)

**Ra-01 Series Driver** —— driver and example firmware for Ai-Thinker's **Ra-01 / Ra-01H / Ra-02** LoRa modules. Three modules, two radios: **Ra-01** and **Ra-02** carry **SX1278** (410 – 525 MHz), **Ra-01H** carries **SX1276** (803 – 930 MHz).

> Datasheets, pinouts and certification files are on the official pages. This repository only holds drivers and example firmware; hardware parameters follow the official documentation. The vendor manual shared by all three modules (RA0102 UART demo, V2.0.0) is in [`Docs/`](Docs/).

---

## 1. Repository layout

### [Ra-01](https://docs.ai-thinker.com/ra-01/)

> Folder: [`Ra-01/`](Ra-01/)

| Item | Value |
|------|-------|
| Radio | SX1278 |
| Frequency | 410 – 525 MHz |
| Modulation | LoRa / (G)FSK / OOK |
| Size | 17 × 16 × 3.2 mm |
| Antenna | through-hole / half-hole |
| Reference range | ~2.8 km with spring antenna |

### [Ra-01H](https://docs.ai-thinker.com/ra-01h/)

> Folder: [`Ra-01H/`](Ra-01H/)

| Item | Value |
|------|-------|
| Radio | SX1276 |
| Frequency | 803 – 930 MHz |
| Modulation | LoRa / (G)FSK / OOK |
| Size | 17 × 16 × 3.2 mm |
| Antenna | half-hole / through-hole |
| Reference range | ~2.8 km with spring antenna |

### [Ra-02](https://docs.ai-thinker.com/ra-02/)

> Folder: [`Ra-02/`](Ra-02/)

| Item | Value |
|------|-------|
| Radio | SX1278 |
| Frequency | 410 – 525 MHz |
| Modulation | LoRa / (G)FSK / OOK |
| Size | 17 × 16 × 3.2 mm |
| Antenna | IPEX (U.FL) generation-1 connector |
| Reference range | ~4.0 km with suction-cup antenna |

### STM32F103C8T6 examples already included

| Module | Folder | Content | Channel |
|--------|--------|---------|---------|
| `Ra-01/` | `STM32F103C8T6-Demo` | official loradriversdk v2.0.0: UART link + TX/RX/CAD | 435 MHz |
| `Ra-01/` | `STM32F103C8T6-PingPong` | official sx127xdriver v1.0.0: PING/PONG auto master/slave | 434 MHz |
| `Ra-01/` | `STM32F103C8T6-LedControl` | official sx127xled point-to-point control (vendor HEX kept) | 470.5 MHz |
| `Ra-01H/` | `STM32F103C8T6-Demo` | 868 MHz build of the TX/RX demo | 868 MHz |
| `Ra-01H/` | `STM32F103C8T6-PingPong` | 868 MHz build of PingPong | 868 MHz |
| `Ra-01H/` | `STM32F103C8T6-LedControl` | 868 MHz build of the LED demo | 868 MHz |
| [`Ra-02/`](Ra-02/) | [`Demo`](Ra-01/STM32F103C8T6-Demo) / [`PingPong`](Ra-01/STM32F103C8T6-PingPong) / [`LedControl`](Ra-01/STM32F103C8T6-LedControl) / [`CubeMX PingPong`](Ra-01/STM32F103C8T6-CubeMX-PingPong) | shared with `Ra-01/`: same code, only the antenna differs; see [`Ra-02/README.md`](Ra-02/README.md) | 435 / 434 / 470.5 / 470 MHz |

> **Note**: the three 868 MHz Ra-01H builds in Ra-01H/ are still under manual verification and are deliberately left out of the commits for now. The folders stay on disk; they will be committed once verified.

![PING/PONG serial log — Ra-01/STM32F103C8T6-CubeMX-PingPong](Assets/CubeMX-PingPong/pingpong-serial-log-master-slave.png)

*`Ra-01/STM32F103C8T6-CubeMX-PingPong` (the CubeMX + HAL rebuild): master left, slave right, 470 MHz at bench distance.*

> The Ra-01H builds additionally fix the SX1276 LF/HF front-end selection and `RegDetectOptimize`; they are valid for Ra-01H hardware only. `Ra-02/` does not duplicate the code: [`Ra-02/README.md`](Ra-02/README.md) is the index into the `Ra-01/` projects — the project exists once, edit in `Ra-01/` and both modules see it.

---

## 2. Differences

| Item | Ra-01 | Ra-01H | Ra-02 |
|------|-------|--------|-------|
| Radio | SX1278 | **SX1276** | SX1278 |
| Frequency | 410 – 525 MHz | **803 – 930 MHz** | 410 – 525 MHz |
| Antenna | through-hole / half-hole | half-hole / through-hole | **IPEX gen-1 connector** |
| Replaceable antenna | solder or adapter | solder or adapter | **yes, plug-in** |
| Size | 17 × 16 × 3.2 mm | 17 × 16 × 3.2 mm | 17 × 16 × 3.2 mm |
| Reference range | 2.8 km (spring) | 2.8 km (spring) | 4.0 km (suction cup) |

Ra-01 and Ra-02 share the identical radio section, so one SX1278 driver and one register table serve both.

---

## 3. Common interface

| Signal | Notes |
|--------|-------|
| 3.3V / GND | **3.3 V only**, ~120 mA peak during TX; never apply 5 V |
| NSS (CS) | SPI chip select, active low |
| SCK / MOSI / MISO | SPI, up to 10 MHz |
| RESET | active low |
| DIO0 | usually TxDone / RxDone |
| DIO1 – DIO5 | RxTimeout, FhssChangeChannel, CadDone, etc. |
| ANT | through-hole / half-hole pad, or IPEX connector on Ra-02 |

All signals are 3.3 V; level shifting is required when driven by 5 V MCUs. Pin numbering and mechanical dimensions follow each module's official pinout drawing.

---

## 4. Band and compliance

| Module | Band | Typical channels |
|--------|------|------------------|
| Ra-01 / Ra-02 | 410 – 525 MHz | 433.0 / 433.92 / 470 / 490 MHz (470–510 MHz is the common LoRa band in China) |
| Ra-01H | 803 – 930 MHz | 868 MHz (EU), 915 MHz (US) |

Output power, duty cycle and channel must comply with local regulations (SRRC in China, ETSI EN 300 220 in EU, FCC Part 15.247 in US). Range figures are vendor line-of-sight references, not acceptance criteria.

---

## 5. Build and flash

Follow each project's own README (layout, pins, radio settings, build, flashing, caveats). Repository-wide conventions:

1. All six projects included so far are **Keil MDK / ARM Compiler 5** projects, Target `STM32F103C8`, defines `STM32F10X_MD, USE_STDPERIPH_DRIVER`; switch the target compiler if only AC6 is installed.
2. Drivers live under the project's `radio/` or `SX127X/`, named `sx127x.c/.h` or `sx1276.c/.h`; SX1278 and SX1276 share the register definitions and only differ in the band configuration table.
3. Prebuilt images go to each project's `Objects/`, named `<MCU>-<module>-<role>.hex`. The root `.gitignore` excludes `**/Objects/` and `*.hex`, so committing them needs `git add -f`.

---

## 6. Notes

- Hardware specifications are not duplicated here; see [docs.ai-thinker.com](https://docs.ai-thinker.com/) for the authoritative pages.
- Antennas matter more than register settings: insufficient ground plane on Ra-01 / Ra-01H soldered antennas easily costs several dB, and IPEX pigtails on Ra-02 must stay 50 Ω.
- Any "measured" figure in this repository is a relative result on one board and one antenna, not a guaranteed device value.
