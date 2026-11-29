# Ra-01 (SX1278, 470 MHz) on STM32F103C8T6 — CubeMX PING/PONG

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

A PING/PONG link built from an empty **STM32CubeMX** project (HAL, not StdPeriph), running Semtech's `sx1276` driver: two boards elect master/slave on their own, answer each other over LoRa and print RSSI/SNR on the UART. Unlike the vendor samples in this repository, this one is generated end to end with CubeMX, so the clock tree, GPIO, SPI and NVIC setup can be regenerated and audited — and this README is the full recipe, from empty project to a working log.

- Module: Ra-01 (SX1278)
- MCU: STM32F103C8T6, HSE 8 MHz → 72 MHz
- Project: Keil MDK, `MDK-ARM/RA01.uvprojx`, Device `STM32F103C8`
- UART: USART1 = PA9 (TX) / PA10 (RX), 115200-8-N-1
- Default RF: 470 MHz, +20 dBm, BW 125 kHz, SF7, CR 4/5
- Frame: 4-byte ASCII `PING` / `PONG`

---

## 1. Layout

```
STM32F103C8T6-CubeMX-PingPong/
├── Core/                  # main.c (PING/PONG state machine), stm32f1xx_it.c, MSP, clock
├── Drivers/               # STM32F1xx HAL + CMSIS (trimmed to Core/Device/Include)
├── HAL/                   # sx1276-board.c/.h — SPI1, RESET, NSS, DIO, TCXO
├── radio/
│   ├── sx1276/            # sx1276.c/.h + FSK / LoRa register headers
│   └── radio.h            # Radio.Init / SetChannel / Send / Rx / Sleep
├── MDK-ARM/               # RA01.uvprojx, startup file, RTE
├── Docs/img/              # CubeMX page-by-page screenshots used below
├── RA01.ioc               # CubeMX project — open it to regenerate the HAL skeleton
├── .mxproject
└── keilkill.bat           # deletes build output
```

## 2. Pins

| Signal | STM32F103C8T6 | Note |
|--------|---------------|------|
| NSS | PA4 | GPIO_Output, software chip select |
| SCK | PA5 | SPI1 |
| MISO | PA6 | SPI1 |
| MOSI | PA7 | SPI1 |
| RESET | PB10 | GPIO_Output, active low |
| DIO0 | PB0 | EXTI0, TxDone / RxDone |
| DIO1 | PB1 | EXTI1, RxTimeout / CadDone |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1 |
| SWD | PA13 / PA14 | ST-LINK |

| Module | Board | USB-TTL |
|--------|-------|---------|
| 3.3V / GND | 3.3V / GND | — |
| — | PA9 / PA10 | RXD / TXD |
| — | GND + PA13/PA14 | GND + SWDIO/SWCLK (ST-LINK) |

> Everything on the module side is 3.3 V. NSS is a plain GPIO output, not the SPI peripheral's hardware chip select: one register access is two bytes (address + data) and the select must stay low across both.

## 3. Default radio settings

| Item | Value | Where |
|------|-------|-------|
| Frequency | 470 MHz (`470000000`) | `Radio.SetChannel()` in `Core/Src/main.c` |
| Modem | LoRa | `Radio.SetTxConfig()` / `SetRxConfig()` |
| Bandwidth | 125 kHz (arg `0`) | same |
| Spreading factor | SF7 | same |
| Coding rate | 4/5 (arg `1`) | same |
| Preamble | 8 symbols | same |
| Output power | +20 dBm (PA_BOOST) | `SetTxConfig` |
| CRC / header | CRC on, explicit header | `SetTxConfig` |
| Payload | 4 bytes ASCII (`PING` / `PONG`) | `Radio.Send(Buffer, 4)` |
| Rx timeout | 1000 ms per window | `Radio.Rx(1000)` |

## 4. How it runs

1. Both boards boot with `isMaster = true` and immediately arm `Radio.Rx(1000)`.
2. A board that receives a `PING` while still master demotes itself (`isMaster = false`), so one master and one slave settle out without configuration.
3. Master: sends `PING`, on `PONG` waits 1 s and sends the next `PING`. Slave: on `PING` replies `PONG` after 10 ms, then re-arms RX.
4. Every frame is logged (`Received! RSSI:-12x SNR:-x`, `Sent OK!`); timeouts go through `RX_TIMEOUT / RX_ERROR / TX_TIMEOUT` and re-arm automatically.

Hardware needed for a two-board test: 2 × Ra-01, 2 × STM32F103C8T6 board, 2 × USB-TTL (3.3 V), 2 × ST-LINK, dupont wires and USB cables.

## 5. Building it from an empty CubeMX project

### 5.1 MCU and clock

New project, pick **STM32F103C8Tx**, let CubeMX fetch the matching HAL firmware package (F1 v1.8.x).

![MCU selection](Docs/img/01-cubemx-mcu-selection.png)

Clock tree: HSE 8 MHz (crystal on the board) → PLL ×9 → SYSCLK 72 MHz, AHB /1, APB1 /2 (36 MHz), APB2 /1 (72 MHz).

![Clock configuration](Docs/img/09-clock.png)

### 5.2 Peripherals, page by page

**GPIO** — four pins:

| Pin | Mode | Label |
|-----|------|-------|
| PA4 | GPIO_Output | SX1278_NSS |
| PB10 | GPIO_Output | SX1278_RST |
| PB0 | GPIO_EXTI0 | SX1278_DIO0 |
| PB1 | GPIO_EXTI1 | SX1278_DIO1 |

![GPIO](Docs/img/02-gpio.png)

**RCC** — HSE as *Crystal/Ceramic Resonator*.

![RCC](Docs/img/03-rcc.png)

**TIM3** — plain time base for the radio timeout: internal clock, PSC 71 (1 µs tick). This project shares one timer; a real product should give the radio its own timer, or move to a software timer, so application timing cannot stretch the airtime timeout.

![TIM3](Docs/img/04-tim3.png)

**SYS** — Debug *Serial Wire*, Timebase *SysTick*.

![SYS](Docs/img/05-sys-debug.png)

**SPI1** — Full-Duplex Master, 8 bit, **CPOL = High, CPHA = 2Edge**, prescaler /8 (≈9 MHz), NSS *Disable* (software chip select), MSB first.

![SPI1](Docs/img/06-spi1.png)

**USART1** — Asynchronous, 115200, 8-N-1, no flow control.

![USART1](Docs/img/07-usart1.png)

**NVIC** — enable EXTI line 0, EXTI line 1 (DIO0/DIO1) and TIM3 global interrupt.

![NVIC](Docs/img/08-nvic.png)

Generate with **MDK-ARM V5** as toolchain.

## 6. Porting the SX1276 driver

The vendor example is StdPeriph, so the board layer has to be rewritten for HAL. Files to copy into the generated project:

| Source | Purpose |
|--------|---------|
| `radio/radio.h` | generic radio interface (`Radio.Init/SetChannel/Send/Rx/Sleep`) |
| `radio/sx1276/sx1276.h` | SX1276 driver header |
| `radio/sx1276/sx1276.c` | driver core (LoRa + FSK + OOK + CAD) |
| `radio/sx1276/sx1276Regs-Fsk.h` | FSK register map |
| `radio/sx1276/sx1276Regs-LoRa.h` | LoRa register map |
| `HAL/sx1276-board.h` | board layer header |
| `HAL/sx1276-board.c` | board layer: SPI, reset, DIO, TCXO |

### 6.1 `HAL/sx1276-board.h`

```c
#include "main.h"                     // pin macros come from CubeMX

uint8_t Sx1276SpiInOut(uint8_t data); // HAL SPI works on uint8_t, not uint16_t
```

### 6.2 `HAL/sx1276-board.c`

Delete the StdPeriph pin defines (CubeMX owns the GPIO) and borrow the CubeMX handles:

```c
extern TIM_HandleTypeDef htim3;
extern SPI_HandleTypeDef hspi1;

void SX1276DelayMs(uint32_t delayMs)
{
  HAL_Delay(delayMs);
}

void SX1276IoInit(void)
{
  /* empty: SPI1 and the GPIOs are already initialised by CubeMX */
}

void SX1276IoIrqInit(DioIrqHandler **irqHandlers)
{
  g_irqHandlers = irqHandlers;   /* keep the double pointer, the IRQ handler uses it */
}

void SX1276Reset(void)
{
  HAL_GPIO_WritePin(SX1278_RST_GPIO_Port, SX1278_RST_Pin, GPIO_PIN_RESET);
  HAL_Delay(1);
  HAL_GPIO_WritePin(SX1278_RST_GPIO_Port, SX1278_RST_Pin, GPIO_PIN_SET);
  HAL_Delay(6);
}

void Sx1276SetNSS(bool lev)
{
  HAL_GPIO_WritePin(SX1278_NSS_GPIO_Port, SX1278_NSS_Pin, lev ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

uint8_t Sx1276SpiInOut(uint8_t data)
{
  uint8_t rxData = 0;
  if (HAL_SPI_TransmitReceive(&hspi1, &data, &rxData, 1, 100) == HAL_OK)
  {
    return rxData;
  }
  return 0xFF;
}
```

The timeout the driver arms through `TIM3_Int_Init` / `TIM_Cmd` becomes HAL calls:

```c
/* start */
uint32_t arr = (timeoutMs * 10) - 1;
__HAL_TIM_SET_AUTORELOAD(&htim3, arr);
__HAL_TIM_SET_COUNTER(&htim3, 0);
HAL_TIM_Base_Start_IT(&htim3);

/* stop */
HAL_TIM_Base_Stop_IT(&htim3);
```

### 6.3 `Core/Src/stm32f1xx_it.c`

Drop the StdPeriph `EXTI0_IRQHandler` / `EXTI1_IRQHandler` / `TIM3_Int_Init` bodies and forward the DIO lines to the driver's callback table:

```c
#include "sx1276-board.h"
#include "sx1276.h"

extern DioIrqHandler **g_irqHandlers;

void EXTI0_IRQHandler(void)
{
  if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_0) != RESET)
  {
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_0);
    g_irqHandlers[0]();
  }
}

void EXTI1_IRQHandler(void)
{
  if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_1) != RESET)
  {
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_1);
    g_irqHandlers[1]();
  }
}
```

## 7. Application layer (`Core/Src/main.c`)

Headers for the radio, and the `printf` retarget — with **Use MicroLIB** ticked in *Options for Target → Target*:

![Use MicroLIB](Docs/img/10-use-microlib.png)

```c
#include <stdio.h>
#include <string.h>
#include "radio.h"
#include "sx1276.h"

int fputc(int ch, FILE *f)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
```

State machine and globals:

```c
typedef enum { LOWPOWER, RX, RX_TIMEOUT, RX_ERROR, TX, TX_TIMEOUT } States_t;

static RadioEvents_t RadioEvents;
States_t State = LOWPOWER;
bool isMaster = true;
int8_t RssiValue = 0;
int8_t SnrValue = 0;
uint8_t Buffer[64];
uint16_t BufferSize = 64;
```

Radio setup — both boards must use byte-identical parameters, otherwise nothing is heard:

```c
printf("Lora Init...\r\n");

RadioEvents.TxDone = OnTxDone;
RadioEvents.RxDone = OnRxDone;
RadioEvents.TxTimeout = OnTxTimeout;
RadioEvents.RxTimeout = OnRxTimeout;
RadioEvents.RxError = OnRxError;

Radio.Init(&RadioEvents);
Radio.SetChannel(470000000);
Radio.SetTxConfig(MODEM_LORA, 20, 0, 0, 7, 1, 8, false, true, false, 0, false, 3000);
Radio.SetRxConfig(MODEM_LORA, 0, 7, 1, 0, 8, 5, false, 0, true, false, 0, false, true);

printf("Lora OK\r\n");
printf(isMaster ? "Master mode\r\n" : "Slave mode\r\n");
Radio.Rx(1000);
```

Callbacks and the timeout hook:

```c
void OnTxDone(void)  { Radio.Sleep(); State = TX; }
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr)
{
  Radio.Sleep();
  BufferSize = size;
  memcpy(Buffer, payload, size > sizeof(Buffer) ? sizeof(Buffer) : size);
  RssiValue = rssi;
  SnrValue = snr;
  State = RX;
}
void OnTxTimeout(void) { Radio.Sleep(); State = TX_TIMEOUT; }
void OnRxTimeout(void) { Radio.Sleep(); State = RX_TIMEOUT; }
void OnRxError(void)   { Radio.Sleep(); State = RX_ERROR; }

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM3) { SX1276OnTimeoutIrq(); }
}
```

Main loop — reply logic plus 1 s pacing on the master:

```c
switch (State) {
  case RX:
    printf("Received! RSSI:%d SNR:%d\r\n", RssiValue, SnrValue);
    if (isMaster) {
      if (strncmp((char *)Buffer, "PING", 4) == 0) {
        isMaster = false;                 /* another master exists, step down */
        Radio.Rx(1000);
      } else if (strncmp((char *)Buffer, "PONG", 4) == 0) {
        memcpy(Buffer, "PING", 4);
        HAL_Delay(1000);
        Radio.Send(Buffer, 4);
      }
    } else {
      if (strncmp((char *)Buffer, "PING", 4) == 0) {
        memcpy(Buffer, "PONG", 4);
        HAL_Delay(10);
        Radio.Send(Buffer, 4);
      }
    }
    State = LOWPOWER;
    break;
  case TX:
    printf("Sent OK!\r\n");
    Radio.Rx(1000);
    State = LOWPOWER;
    break;
  case RX_TIMEOUT:
  case RX_ERROR:
    printf("RX Timeout/Error!\r\n");
    if (isMaster) { memcpy(Buffer, "PING", 4); HAL_Delay(1000); Radio.Send(Buffer, 4); }
    else          { Radio.Rx(1000); }
    State = LOWPOWER;
    break;
  case TX_TIMEOUT:
    printf("TX Timeout!\r\n");
    Radio.Rx(1000);
    State = LOWPOWER;
    break;
  default:
    break;
}
```

## 8. Build, flash, expected output

1. Open `MDK-ARM/RA01.uvprojx`, Target `RA01`, Device `STM32F103C8`.
2. Tick **Use MicroLIB**; `printf` goes out on `huart1` (PA9/PA10).
3. Board A: keep `isMaster = true`. Board B: keep `true` (the election demotes one) or set `false`.
4. Flash both over SWD, reset, open the terminal at 115200-8-N-1.

Expected: master `PING received, send PING in 1s` / `Sent OK!`, slave `PING received, reply PONG` / `Sent OK!`, both around -12x dBm at bench distance. The two-board capture is in the repository root, [`Assets/CubeMX-PingPong`](../../../Assets/CubeMX-PingPong/).

> ARM Compiler 5 (AC5) project. AC6-only machines must switch the target compiler.

## 9. Troubleshooting

| Symptom | Cause | Fix |
|---------|-------|-----|
| DIO interrupt fires, radio does nothing | `g_irqHandlers` never assigned | `SX1276IoIrqInit()` must store the double pointer, `stm32f1xx_it.c` must `extern` it |
| Init fails, `RegVersion` (0x42) reads something other than 0x12 | SPI mode or NSS wrong | CPOL = High, CPHA = 2Edge; NSS as GPIO_Output driven manually across the two-byte transfer |
| Slave never receives | TX/RX parameters differ | compare frequency, BW, SF, CR, preamble, CRC, IQ inversion, sync word (0x1424) |
| Nothing on the terminal | MicroLIB off, baud mismatch, wrong UART handle | tick **Use MicroLIB**, 115200 on both sides, `fputc` on the UART you actually wired |
| First exchange OK, then silence | `Radio.Sleep()` without re-arming | `Radio.Rx(1000)` after each TX, and handle `TX_TIMEOUT` / `RX_TIMEOUT` back into RX |
| Close-range `RX Timeout/Error` | +20 dBm saturating the receiver | pull the boards apart, or drop power to 10–14 dBm for bench tests |

## 10. Notes

- `RA01.ioc` is included on purpose: without it the project is a pile of generated files nobody can regenerate. Opening it in CubeMX and pressing *Generate* rewrites `Core/` but keeps `USER CODE` blocks.
- The 470 MHz channel is a Chinese ISM allocation; outside China check the local band plan — `SetChannel()` will happily transmit out of band.
- Cleared out relative to a raw CubeMX export: build intermediates (`MDK-ARM/RA01/`, `*.axf`, `*.hex`, `*.map`), `*.uvguix.*`, `.workbuddy`, and the unused CMSIS packs (`DSP`, `NN`, `RTOS`, `RTOS2`, `Core_A`, `docs`, `Lib`) — 921 files to 287, no functional change.
- RSSI near -12x dBm is a bench result at +20 dBm and short range; it says nothing about link budget. Keep antennas on and separate the boards for meaningful numbers.
- The 868 MHz sibling in `Ra-01H/` changes the log UART and the DIO dispatch as well as the channel — read its README before copying register settings across.
