# Ra-05 (SX1281, 2426 MHz) on AI8051U — Keil C51 TX/RX demo

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

A port of the STM32F103C8T6 demo in this repository to **AI8051U** (8051 core, Keil C51 toolchain). The radio stack is carried over intact — the SX1281 protocol layer and its HAL keep the same API and the same behaviour — and only the platform layer (SPI, GPIO, timers, UART) plus the C51 syntax level needed rewriting. `SEND_MODE` picks the TX or the RX build, and UART1 prints every IRQ event so two boards can be watched side by side.

- Module: Ra-05 (SX1281, 2400–2500 MHz); **Ra-05U uses this same project** through a symlink — same chip, same pins, only the antenna differs
- MCU: AI8051U, **33.1776 MHz internal IRC** (this value must match the STC-ISP download setting, see §6)
- Toolchain: Keil C51 (`Demo.uvproj`, `uAC6=0`; the template device *STC8051U-8Bit Series* is kept — the SFR header covers AI8051U)
- UART: UART1, **9600-8-N-1** by default, 115200 optional
- Default RF: 2426 MHz, +13 dBm, BW 1600 kHz, SF10, CR 4/7, preamble 20, CRC on, variable-length packets
- Payload: `SendTest_1` in a 20-byte buffer; the receiver prints `RX size: 20`
- Footprint: 17 750 B code (27% of 64 KB flash), 1234 B XRAM (3.8% of 32 KB), 19.2 B internal data

---

## 1. Layout

```
AI8051U-Demo/
├── Demo.uvproj                  # Keil C51 project (source groups, .\Source\Ra05 include path,
│                                #   linker RESERVE 0000H-0080H to protect the vector area)
├── Demo.uvopt                   # target/debug options
├── Source/
│   ├── MCUx51_XSFR_STC8U_8Bit.H # vendor SFR definitions (untouched)
│   ├── My_Task/main.c           # application: radio_init, demo TX/RX flow, six callbacks
│   └── Ra05/                    # everything added or adapted for this port
│       ├── ai8051_port.h        # uint8_t/…/bool/NULL, PORT_DISABLE_IRQ macros
│       ├── ai8051_bsp.h         # pin map (sbit), clock constants, build switches
│       ├── ai8051_bsp.c         # SPI1, GPIO, T0 delay, UART1 + putchar, heartbeat, self-test
│       ├── port_int_vec.a51     # P1 interrupt vector bridge (0x0133H → 0x006BH)
│       ├── radio.h              # Radio API interface (vendor, unchanged)
│       ├── sx1281.h / sx1281.c  # protocol layer (C51 syntax fixes only)
│       └── sx1281-hal.h / .c    # HAL layer: STM32 HW-SPL calls → BSP calls
└── keilkill.bat                 # removes build output
```

Every port change is marked with `[移植适配]` / `[适配点]` comments, and each adapted file carries a header block summarising its changes.

## 2. Pins

| AI8051U | Direction | Ra-05 | Note |
|---------------|-----------|-------|------|
| P1.7 | output | **SCLK** | hardware SPI1 clock (pin group SPI_S1=0 / SPI_S0=0) |
| P1.5 | output | **MOSI** | hardware SPI1 data out |
| P1.6 | input | **MISO** | hardware SPI1 data in, high-impedance input |
| P1.4 | output | **NSS** | software chip select (SSIG=1, the hardware SS pin is released) |
| P3.5 | output | **RESET** | module reset, active low, push-pull |
| P3.4 | input | **BUSY** | high = busy, quasi-bidirectional with internal weak pull-up |
| P1.0 | input | **DIO1** | IRQ output 1 (optional rising-edge port interrupt) |
| P1.1 | input | DIO2 | IRQ output 2 |
| P1.2 | input | DIO3 | IRQ output 3 |
| P3.x | I/O | UART1 RXD / TXD | debug port, **P_SW1 never written** — reset-default pin group, see §8 |
| P2.0 | output | heartbeat LED | optional; the original dual PC0/PC1 LEDs are reduced to one pin |

All pin mapping lives in the `sbit` block of `Source/Ra05/ai8051_bsp.h`; if your board wires the module differently, change that block only — the protocol and HAL layers do not care.

> Only DIO1 is used: the demo polls the IRQ status register, and `RA05_DIO1_IRQ_EN 0` keeps the P1 interrupt path compiled out. Set it to 1 to get interrupt-driven IRQs (the vector bridge and ISR are already in the project).

## 3. Default radio settings

| Item | Value | Where |
|------|-------|-------|
| Frequency | 2426 MHz (`2426000000UL`) | `RF_BL_ADV_CHANNEL_38` in `Source/My_Task/main.c` |
| Output power | +13 dBm | `TX_OUTPUT_POWER`, `Radio.SetTxParams` |
| Bandwidth | 1600 kHz | `LORA_BW_1600` |
| Spreading factor | SF10 | `LORA_SF10` |
| Coding rate | 4/7 | `LORA_CR_4_7` |
| Preamble | 20 symbols | `packetParams.Params.LoRa.PreambleLength` |
| Packet | variable length, CRC on, IQ normal | `packetParams` |
| Buffer / payload length | 20 bytes | `BUFFER_SIZE` |
| Tx timeout | 10 000 ms (1000 µs ticks) | `TX_TIMEOUT_VALUE` |
| Rx timeout | 0xFFFF ticks per re-arm (≈65.5 s), then re-armed in the callback | `SX1281SetRx` |
| Role | `SEND_MODE 1` = TX build, `0` = RX build | `SEND_MODE` |

The initialisation also writes the two SX1281 compensation registers the vendor flow relies on: `0x093C = 0x01` (frequency-error compensation, fixed by the manual) and `0x0925` (per-SF trimming — `0x32` for SF9…SF12).

## 4. How it runs

`HwInit()` → banner → `Radio.Init(&Callbacks)` → `Radio.SetRegulatorMode(USE_DCDC)` → `radio_init()` → firmware version → `SetDioIrqParams` → first `SendPayload` → `while (1)` polling `Radio.GetIrqStatus()` and dispatching `SX1281ProcessIrqs()`.

TX build: sends `SendTest_1`, and every `OnTxDone` re-sends the same payload; `OnTxTimeout` sends `12345`. RX build: enters RX with a 0xFFFF-tick window, `OnRxDone` prints `RX size` and the payload then re-arms, `OnRxTimeout` / `OnRxError` re-arm as well.

Two 8051-specific notes about the calls: C51 refuses indirect calls whose arguments exceed 7 register bytes (error **C212**), so the three struct-argument interfaces (`SetRx`, `SetDioIrqParams`, `SendPayload`) are invoked directly as `SX1281SetRx` / `SX1281SetDioIrqParams` / `SX1281SendPayload` — the `Radio` function-pointer interface itself is still complete. And `(TickTime_t){...}` compound literals do not exist in C89, so a local variable is filled field by field.

## 5. What the port changed

| # | Vendor / STM32 style | C51 problem | Fix | Files |
|---|----------------------|-------------|-----|-------|
| 1 | locals named `code` / `data` | reserved words in C51 | renamed `lineCode` / `uartData` / `regData` | `sx1281.c`, `sx1281-hal.c`, `ai8051_bsp.c` |
| 2 | `(TickTime_t){...}` | C99 compound literal | local variable, fields assigned | `main.c` |
| 3 | `Radio.SetRx/SetDioIrqParams/SendPayload` through function pointers | C212, arguments > 7 bytes | direct calls to the same implementations | `main.c` |
| 4 | `for (int i = 0; …)` | C90 forbids declarations in `for` | declarations hoisted | `sx1281.c` etc. |
| 5 | `TickTime_t.Step` typed as an enum | struct grew past the register limit, worsening C212 | `uint8_t` (all values fit) | `sx1281.h` |
| 6 | STM32 `printf` retarget | C51 needs `putchar()` | `putchar()` in the BSP drives UART1 | `ai8051_bsp.c` |
| 7 | P1 port interrupt is vector 38 | Keil C51 only maps 0…31 (< 0x0100H) | `port_int_vec.a51` puts `LJMP 006BH` at 0x0133H; ISR declared as interrupt 13; default polling path does not enable it | `port_int_vec.a51`, `ai8051_bsp.c` |
| 8 | plain code segments can land in 0x0000–0x0080 | vector area overwritten | linker `RESERVE (0000H-0080H)` | `Demo.uvproj` |
| 9 | leftover typo `SX120HalWakeup` | does not compile | corrected to `SX1281HalWakeup` | `sx1281-hal.c` |

Nothing was cut functionally: the full `Radio` API surface, the IRQ dispatcher and all six application callbacks are present. `SX1281GetFrequencyError()` keeps its `double`; C51 treats double as 32-bit IEEE-754 and pulls in `C51FPL.LIB` (~2–3 KB) — delete that one function if you need the space.

## 6. Build and flash

1. Open `Demo.uvproj` in **Keil C51** (V5.x, C51 toolchain, `uAC6=0`).
2. *Project → Rebuild all target files*. Expect **0 errors**; the `L16` (uncalled segment) notes are the intentionally kept, unused API functions. Output: `Objects/STC8U_Demo.hex`.
3. STC-ISP: device **AI8051U** (listed under the 34K64 part name), IRC **33.1776 MHz**, load the hex, then power the board. The clock choice is mandatory: baud rate, delays and timeout thresholds are all derived from `F_SYSCLK = 33177600UL` in `ai8051_bsp.h`.
4. Serial terminal: **9600-8-N-1** by default (`UART1_BAUD_9600 1`). Set it to `0` and rebuild for 115200 (`TH1 = 0xF7` / `TH2 = 0xFFB8`).

If the IDE complains about a missing C51 toolchain, the command-line build is equivalent and was used to verify the numbers above.

## 7. Expected output

```
[UART1] pin=default (P_SW1 untouched, expect P3.0/P3.1)
[UART1] baud src=T1 9600bps reload=0x94 TR1=1
[UART1] init OK
[BSP] port ok
[BSP] spi ok
[BSP] t0 ok
[BSP] EA on
/***********************************************
*             SX1281 LoRa_PingPong            *
* version:V1.0                                *
...
The version: 0xa9b7
```

TX build keeps printing `<>>>>>>>>OnTxDone`; RX build prints `<>>>>>>>>OnRxDone,Order number: n`, `RX size: 20, data: SendTest_1`. The run stops at the last marker printed — that is the stage that failed.

![TX/RX serial log — AI8051U bench](../../Assets/AI8051U-Demo/txrx-serial-log.png)

*`Ra-05/AI8051U-Demo` (AI8051U, 9600 baud): sender left, receiver right, 2426 MHz at bench distance.*

## 8. The UART1 bring-up story (read this before blaming the hardware)

First flash produced no output at all. Root cause, verified against the AI8051U manual: `AUXR` resets with `S1BRT = 1`, i.e. UART1's baud clock defaults to **timer 2** (manual §19.4.4), and timer 2 is neither configured nor started in a T1-based project. With no baud clock, `TI` never rises, so `while (!TI)` in `putchar()` blocks forever and the firmware dies inside its first `printf`. Two fixes went in:

1. The baud source is now explicit — either T1 mode 2 (`UART1_BAUD_SRC_T1 = 1`, `AUXR &= ~S1BRT`) or T2 (`= 0`, `AUXR |= S1BRT | T2x12 | T2R`). Never leave `S1BRT` at its reset value by accident.
2. `putchar()` has a 50 ms software timeout (`PUTCHAR_TIMEOUT_LOOPS`, 32-bit counter — a 16-bit one wraps and never times out), which sets a sticky error flag instead of hanging.

`P_SW1` is deliberately **not touched**: writing `S1_S0` (the STC8H mapping for "group 01") made UART1 vanish entirely on this board, while the vendor example 0102 — which also leaves `P_SW1` alone — printed on P3.6/P3.7. So the pin group in use is the reset default, but whether that default is P3.0/P3.1 (as the self-test text above assumes) or P3.6/P3.7 (as the bench evidence suggests) is still unconfirmed. If you get nothing, probe both pairs before suspecting the code.

Diagnostics added along the way: a 3-blink LED burst at power-on before the first `printf` (proves the MCU runs even with a dead UART), a 500 ms heartbeat on P2.0 that speeds up to 125 ms when the TX error flag is set, `[UART1] RX echo:` line echo for the receive path, and a rate-limited `TX TIMEOUT occurred` message (once per 1000 loops).

## 9. Troubleshooting

| Symptom | Meaning | What to do |
|---------|---------|------------|
| Garbled text, heartbeat normal | clock mismatch | STC-ISP IRC must be 33.1776 MHz, matching `F_SYSCLK` |
| No output, 3-blink burst visible | MCU fine, UART channel wrong | try 115200, swap TX/RX, probe P3.0/P3.1 and P3.6/P3.7 for a waveform |
| No output, no blink | MCU not running | supply, reset, download success |
| Markers stop mid-sequence | init failed at that step | the last printed `[UART1]` / `[BSP]` line names the stage |
| Heartbeat but no echo | RX path | verify RXD wiring, send lines terminated with `\n` |
| `C212` on function-pointer calls | indirect call, big struct args | keep the direct `SX1281…` calls |
| Linker error about 0x0000–0x0080 | vector area clash | keep `RESERVE (0000H-0080H)` |
| One packet, then silence | no re-arm | `OnTxDone` / `OnRxTimeout` / `OnRxError` must re-issue TX/RX |

## 10. Notes

- The port is behaviour-identical to the STM32 demo: same RF parameters, same payloads, same callback set — only the platform layer and C51 syntax changed. No functional trimming.
- SPI runs at SYSCLK/4 = 8.29 MHz (`SPCTL = 0xD0`, mode 0, MSB first, software NSS), well inside the SX1281 limit of 18 MHz. For long flying wires, change SPR1/SPR0 to /8 or /16.
- Reset order matters: NSS must be high before the reset pulse; `HwInit()` already does this.
- `BUSY` (P3.4) must be connected — every command waits for it to fall.
- +13 dBm at 2.4 GHz: keep within local regulations and check the antenna match before production.
- Resource use: verified build gives 17 750 B code / 1234 B XRAM / 19.2 B internal data — plenty of headroom for networking, low-power logic or an AT-command shell.
- Ra-05U users: nothing to change. Both modules are SX1281 with identical pin functions; the only difference is the antenna (on-board vs IPEX gen-1).
