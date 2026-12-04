# Ra-01SC (LLCC68, 470.5 MHz) on STM32F103C8T6 — CubeMX TX/RX

[![中文](https://img.shields.io/badge/中文-README-blue)](README.zh-CN.md)

A LoRa link built from an empty **STM32CubeMX** project (HAL, not StdPeriph) around the LLCC68 / SX126x driver: one board runs the TX build and keeps sending `TEST`, the other runs the RX build and prints size, RSSI, SNR and payload. Unlike the vendor samples in this repository, this one is generated end to end with CubeMX, so pins, clock, SPI, USART1, TIM3 and NVIC can be regenerated and audited — and this README is the full recipe.

- Module: Ra-01SC (LLCC68, Semtech SX126x family)
- MCU: STM32F103C8T6, HSE 8 MHz → 72 MHz
- Project: Keil MDK, `MDK-ARM/RA01SC.uvprojx`, Device `STM32F103C8`
- UART: USART1 = PA9 (TX) / PA10 (RX), 115200-8-N-1
- Default RF: 470.5 MHz, +22 dBm, BW 125 kHz, SF9, CR 4/5, preamble 8, CRC on
- Payload: ASCII `TEST` (5 bytes with the trailing `\0`)

---

## 1. Layout

```
STM32F103C8T6-CubeMX-PingPong/
├── Core/                  # main.c (TX/RX test logic), stm32f1xx_it.c (EXTI1 + TIM3), MSP, clock
├── Drivers/               # STM32F1xx HAL + CMSIS (trimmed to Core/Device/Include)
├── HAL/                   # LLCC68STM32F103-board.c — SPI1, NSS, RESET, BUSY, DIO1, soft timers
├── radio/
│   ├── llcc68/            # llcc68.c/.h (chip driver) + radio.c (Radio API wrapper)
│   ├── llcc68-board.h     # board layer header, shared soft-timer state
│   └── radio.h            # Radio.Init / SetChannel / Send / Rx / Standby / IrqProcess
├── MDK-ARM/               # RA01SC.uvprojx, startup file, RTE
├── Docs/img/              # CubeMX page-by-page screenshots used below
├── RA01SC.ioc             # CubeMX project — open it to regenerate the HAL skeleton
├── .mxproject
├── LICENSE / NOTICE
└── keilkill.bat           # deletes build output
```

## 2. Pins

| Signal | STM32F103C8T6 | Note |
|--------|---------------|------|
| NSS | PA4 | GPIO_Output, software chip select |
| SCK | PA5 | SPI1, CPOL Low / CPHA 1Edge |
| MISO | PA6 | SPI1 |
| MOSI | PA7 | SPI1 |
| BUSY | PA0 | GPIO_Input with pull-up — the SX126x family stalls SPI while BUSY is high |
| DIO1 | PB1 | GPIO_EXTI1, rising edge, pull-down |
| RESET | PB14 | GPIO_Output, active low |
| USART1 TX / RX | PA9 / PA10 | 115200-8-N-1, to USB-TTL RXD / TXD |
| SWD | PA13 / PA14 | ST-LINK SWDIO / SWCLK |

BOM for a pair: 2 × Ra-01SC, 2 × STM32F103C8T6 board, 2 × USB-TTL (3.3 V), 2 × ST-LINK, dupont wires.

> The SX126x family differs from SX127x in three pins that matter: **BUSY must be polled before every SPI access**, DIO1 replaces the DIO0/DIO1 pair, and there is no separate DIO0. Missing the BUSY wait is the most common "init fails / version reads 0x00" cause.

## 3. Default radio settings

| Item | Value | Where |
|------|-------|-------|
| Frequency | 470.5 MHz (`470500000`) | `LORA_FRE` in `Core/Src/main.c` |
| Output power | +22 dBm | `LORA_TX_OUTPUT_POWER`, `SetTxConfig` arg 2 |
| Bandwidth | 125 kHz (arg `0`) | `LORA_BANDWIDTH` |
| Spreading factor | SF9 | `LORA_SPREADING_FACTOR` |
| Coding rate | 4/5 (arg `1`) | `LORA_CODINGRATE` |
| Preamble | 8 symbols | `LORA_PREAMBLE_LENGTH` |
| Rx timeout | 5000 ms | `LORA_RX_TIMEOUT_VALUE` |
| Role | `LORA_MODE 1` = TX build, `0` = RX build | `LORA_MODE` |
| Payload | `TEST` + `\0` (5 bytes) | `sendData` / `strlen(sendData) + 1` |

`LORA_MODE` is a compile-time switch: flash one board with `1`, the other with `0`. Both builds use the same RF parameters, otherwise nothing is received.

## 4. How it runs

TX build: `LLCC68ResetInit()` → `LLCC68TimerInit()` → `Radio.Init()` → `SetChannel(470500000)` → `SetTxConfig()` → `Radio.Send("TEST", 5)`; `onTxDone` calls `Radio.Standby()` and re-sends after 1 s, `onTxTimeout` re-sends immediately.

RX build: same init, `SetRxConfig()`, `Radio.Rx(5000)`; `onRxDone` prints `Size / RSSI / SNR / Data` and re-arms RX, `onRxTimeout` / `onRxError` re-arm as well.

Both builds sit in `while (1) { Radio.IrqProcess(); }` — DIO1 is only latched by the EXTI handler, the radio state machine runs in the main loop, which is why `IrqProcess()` must not be blocked by long delays.

## 5. Building it from an empty CubeMX project

### 5.1 MCU

New project, pick **STM32F103C8Tx**, let CubeMX fetch the matching HAL package (F1 v1.8.x).

![MCU selection](Docs/img/01-cubemx-mcu-selection.png)

### 5.2 Peripherals, page by page

**GPIO** — four pins, note the pull resistors:

| Pin | Mode | Label |
|-----|------|-------|
| PA0 | GPIO_Input, pull-up | LLCC68_BUSY |
| PA4 | GPIO_Output, push-pull, high | LLCC68_NSS |
| PB1 | GPIO_EXTI1, rising edge, pull-down | LLCC68_DIO1 |
| PB14 | GPIO_Output, push-pull, high | LLCC68_RST |

![GPIO](Docs/img/02-gpio.png)

**RCC** — HSE as *Crystal/Ceramic Resonator*.

![RCC](Docs/img/03-rcc.png)

**TIM3** — the 1 ms tick behind the soft timers: internal clock, PSC 71. This project shares one timer for the TX and RX timeouts; a real product should give the radio its own timer or move to a software timer.

![TIM3](Docs/img/04-tim3.png)

**SYS** — Debug *Serial Wire*, Timebase *SysTick*.

![SYS](Docs/img/05-sys-debug.png)

**SPI1** — Full-Duplex Master, 8 bit, **CPOL = Low, CPHA = 1Edge**, prescaler /32 (1 Mbit/s), NSS *Disable* (software chip select), MSB first. LLCC68 tolerates SPI up to 16 MHz, but 1 Mbit/s keeps the BUSY-polling loop honest.

![SPI1](Docs/img/06-spi1.png)

**USART1** — Asynchronous, 115200, 8-N-1, no flow control.

![USART1](Docs/img/07-usart1.png)

**NVIC** — enable EXTI line 1 and TIM3 global interrupt; the driver needs both.

![NVIC](Docs/img/08-nvic.png)

**Clock** — HSE 8 MHz → PLL ×9 → SYSCLK 72 MHz, AHB /1, APB1 /2 (36 MHz), APB2 /1 (72 MHz).

![Clock](Docs/img/09-clock.png)

Generate with **MDK-ARM V5**.

## 6. Porting the LLCC68 driver

The vendor example is StdPeriph, so the board layer has to be adapted. Files to copy in:

| Source | Purpose |
|--------|---------|
| `radio/radio.h` | generic radio interface (`Init / SetChannel / Send / Rx / Standby / IrqProcess`) |
| `radio/llcc68-board.h` | board layer header |
| `radio/llcc68/llcc68.h` | chip driver header |
| `radio/llcc68/llcc68.c` | chip driver core |
| `radio/llcc68/radio.c` | Radio API wrapper |
| `HAL/LLCC68STM32F103-board.c` | board entry: SPI, NSS, RESET, BUSY, DIO1, soft timers |

### 6.1 `radio/llcc68-board.h`

The soft-timer state used to live in the board `.c`; move it to the header so `stm32f1xx_it.c` can see it:

```c
typedef struct __softTimer_s
{
    uint8_t  isRun;      /* 0 stopped, 1 running */
    uint32_t delayMs;    /* wake-up delay */
    uint32_t startMs;    /* start timestamp */
} SoftTimer_t;

extern DioIrqHandler *dio1IrqCallback;
extern volatile uint32_t timer_count;
extern SoftTimer_t txTimerHandle;
extern SoftTimer_t rxTimerHandle;
```

### 6.2 `radio/llcc68/llcc68.h`

Drop `#include "radio.h"` — the vendor sample includes the two headers into each other, and the resulting cycle is what makes Keil report `Radio...` types as undefined.

### 6.3 `radio/llcc68/llcc68.c` and `radio/llcc68/radio.c`

Both files lose `delay.h` / `project_config.h` and call `HAL_Delay()` directly:

```c
//LLCC68DelayMs(1);
HAL_Delay(1);
```

### 6.4 `HAL/LLCC68STM32F103-board.c`

Head of the file — CubeMX owns GPIO and SPI, only `main.h` is needed:

```c
#include "main.h"
//#include "project_config.h"
//#include "delay.h"
//#include "HAL_SPI.h"
```

The variables moved to the header stay here as definitions:

```c
DioIrqHandler *dio1IrqCallback = NULL;
volatile uint32_t timer_count = 0;
SoftTimer_t txTimerHandle, rxTimerHandle;
```

Initialisation, reset, BUSY and SPI become HAL calls:

```c
void LLCC68IoInit(void)
{
  /* empty: SPI1 and the GPIOs are already initialised by CubeMX */
}

void LLCC68IoIrqInit(DioIrqHandler *dioIrq)
{
  dio1IrqCallback = dioIrq;
}

void LLCC68ResetInit(void)
{
  HAL_Delay(10);
  HAL_GPIO_WritePin(LLCC68_RST_GPIO_Port, LLCC68_RST_Pin, GPIO_PIN_RESET);
  HAL_Delay(20);
  HAL_GPIO_WritePin(LLCC68_RST_GPIO_Port, LLCC68_RST_Pin, GPIO_PIN_SET);
  HAL_Delay(10);
}

void LLCC68WaitOnBusy(void)
{
  uint32_t u32_count = 0;
  while (HAL_GPIO_ReadPin(LLCC68_BUSY_GPIO_Port, LLCC68_BUSY_Pin) == GPIO_PIN_SET)
  {
    if (u32_count++ > 1000)
    {
      printf("wait busy pin timeout\r\n");
      u32_count = 0;
    }
    HAL_Delay(1);
  }
}

void LLCC68SetNss(uint8_t lev)
{
  HAL_GPIO_WritePin(LLCC68_NSS_GPIO_Port, LLCC68_NSS_Pin, lev ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

uint8_t LLCC68SpiInOut(uint8_t data)
{
  uint8_t rxData = 0;
  if (HAL_SPI_TransmitReceive(&hspi1, &data, &rxData, 1, 1000) == HAL_OK)
  {
    return rxData;
  }
  return 0xFF;
}

void LLCC68TimerInit(void)
{
  txTimerHandle.isRun = 0;
  rxTimerHandle.isRun = 0;
  HAL_TIM_Base_Start_IT(&htim3);
}
```

### 6.5 `Core/Src/stm32f1xx_it.c`

Remove the StdPeriph `EXTI1_IRQHandler` / `TIM3_IRQHandler` bodies and rebuild them on HAL. The timer handler is the soft-timer engine:

```c
#include "radio.h"
#include "LLCC68-board.h"

void EXTI1_IRQHandler(void)
{
  if (__HAL_GPIO_EXTI_GET_IT(LLCC68_DIO1_Pin) != RESET)
  {
    __HAL_GPIO_EXTI_CLEAR_IT(LLCC68_DIO1_Pin);
    if (HAL_GPIO_ReadPin(LLCC68_DIO1_GPIO_Port, LLCC68_DIO1_Pin) == GPIO_PIN_SET)
    {
      if (dio1IrqCallback != NULL) { dio1IrqCallback(NULL); }
    }
  }
}

void TIM3_IRQHandler(void)
{
  if (__HAL_TIM_GET_FLAG(&htim3, TIM_FLAG_UPDATE) != RESET)
  {
    __HAL_TIM_CLEAR_FLAG(&htim3, TIM_FLAG_UPDATE);
    timer_count++;
    if (txTimerHandle.isRun &&
        (timer_count - txTimerHandle.startMs) > txTimerHandle.delayMs)
    {
      txTimerHandle.isRun = 0;
      txTimerHandle.startMs = timer_count;
      RadioOnTxTimeoutIrq(NULL);
    }
    if (rxTimerHandle.isRun &&
        (timer_count - rxTimerHandle.startMs) > rxTimerHandle.delayMs)
    {
      rxTimerHandle.isRun = 0;
      rxTimerHandle.startMs = timer_count;
      RadioOnRxTimeoutIrq(NULL);
    }
  }
}
```

> The subtraction wraps correctly because `timer_count` is `uint32_t`; the vendor version expands it into an explicit `0xFFFFFFFF - start + now` branch — same result, more code.

## 7. Application layer (`Core/Src/main.c`)

Headers and the `printf` retarget (tick **Use MicroLIB**):

![Use MicroLIB](Docs/img/10-use-microlib.png)

```c
#include <stdio.h>
#include <string.h>
#include "radio.h"
#include "LLCC68-board.h"

int fputc(int ch, FILE *f)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
```

Configuration block at the top of the file:

```c
#define LORA_FRE              470500000
#define LORA_TX_OUTPUT_POWER  22
#define LORA_BANDWIDTH        0
#define LORA_SPREADING_FACTOR 9
#define LORA_CODINGRATE       1
#define LORA_PREAMBLE_LENGTH  8
#define LORA_RX_TIMEOUT_VALUE 5000
#define LORA_MODE             1        /* 1 = TX build, 0 = RX build */

const char *sendData = "TEST";
static RadioEvents_t radioEvents;
```

Initialisation, shared by both builds:

```c
static void loraInit(void)
{
  printf("Reset LLCC68...\r\n");
  LLCC68ResetInit();
  printf("Init timer...\r\n");
  LLCC68TimerInit();

  radioEvents.TxDone = onTxDone;
  radioEvents.RxDone = onRxDone;
  radioEvents.TxTimeout = onTxTimeout;
  radioEvents.RxTimeout = onRxTimeout;
  radioEvents.RxError = onRxError;

  printf("Init radio...\r\n");
  Radio.Init(&radioEvents);
  Radio.SetChannel(LORA_FRE);
  printf("Lora OK\r\n");
}
```

TX and RX configurations, selected by `LORA_MODE`:

```c
#if LORA_MODE == 1
static void loraSend(void)
{
  Radio.SetTxConfig(MODEM_LORA, 22, 0, 0, 9, 1, 8, 0, true, false, 0, false, 3000);
  printf("TX Power: %d dBm\r\n", LORA_TX_OUTPUT_POWER);
  Radio.Send((uint8_t *)sendData, strlen(sendData) + 1);
}
#endif

#if LORA_MODE == 0
static void loraReceive(void)
{
  Radio.SetRxConfig(MODEM_LORA, 0, 9, 1, 0, 8, 0, 0, 0, true, false, 0, false, false);
  printf("Waiting for data...\r\n");
  Radio.Rx(LORA_RX_TIMEOUT_VALUE);
}
#endif
```

Callbacks — the TX build re-sends after 1 s, the RX build re-arms:

```c
static void onTxDone(void)
{
  printf("[TX] Done!\r\n");
  Radio.Standby();
#if LORA_MODE == 1
  HAL_Delay(1000);
  Radio.Send((uint8_t *)sendData, strlen(sendData) + 1);
#endif
}

static void onRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr)
{
  printf("[RX] Size: %d RSSI: %d SNR: %d Data: %s\r\n", size, rssi, snr, (char *)payload);
  Radio.Standby();
#if LORA_MODE == 0
  Radio.Rx(LORA_RX_TIMEOUT_VALUE);
#endif
}

static void onTxTimeout(void) { printf("[TX] Timeout!\r\n"); Radio.Standby(); }
static void onRxTimeout(void) { printf("[RX] Timeout\r\n"); Radio.Standby(); }
static void onRxError(void)   { printf("[RX] Error\r\n");   Radio.Standby(); }
```

Entry point:

```c
loraInit();
#if LORA_MODE == 1
loraSend();
#else
loraReceive();
#endif
while (1) { Radio.IrqProcess(); }
```

## 8. Build, flash, expected output

1. Open `MDK-ARM/RA01SC.uvprojx`, Target `RA01SC`, Device `STM32F103C8`; tick **Use MicroLIB**.
2. Board A: `LORA_MODE 1`, rebuild, flash. Board B: `LORA_MODE 0`, rebuild, flash.
3. Reset both, open USART1 at 115200.

Expected: the sender prints `[TX] Done!` then `Sending again: TEST` every second, with driver traces such as `LLCC68SetTxTimerValue(-300)`. The receiver prints `[RX] Done!`, `[RX] Size: 5`, `[RX] RSSI: -112 dBm`, `[RX] SNR: -6 dB`, `[RX] Data: TEST`.

![TX/RX serial log — Ra-01SC CubeMX PingPong](../../Assets/CubeMX-PingPong/txrx-serial-log.png)

*`Ra-01SC/STM32F103C8T6-CubeMX-PingPong` (CubeMX + HAL rebuild): sender left, receiver right, 470.5 MHz at bench distance.*

## 9. Troubleshooting

| Symptom | Cause | Fix |
|---------|-------|-----|
| Keil: `Radio...` types undefined | `radio.h` and `llcc68.h` include each other | remove `#include "radio.h"` from `llcc68.h`; keep it in `main.c`; check *Options → C/C++ → Include Paths* holds `.\radio` and `.\radio\llcc68` |
| Init fails, chip version reads 0x00 or 0xFF | wrong SPI mode, or BUSY not polled | CPOL Low / CPHA 1Edge, NSS as `GPIO_Output`, and `LLCC68WaitOnBusy()` before every transfer |
| RX build never receives | TX/RX parameters differ | compare frequency, BW, SF, CR, preamble, CRC, IQ inversion; all must match |
| Nothing on the terminal | MicroLIB off, baud mismatch, wrong handle | tick **Use MicroLIB**, 115200 both sides, `fputc` on `huart1` |
| One exchange, then silence | TIM3 interrupt never started, or no re-arm in callbacks | `LLCC68TimerInit()` starts TIM3; `onTxDone` / `onRxTimeout` / `onRxError` must re-arm |

## 10. Notes

- `RA01SC.ioc` is included on purpose: without it this is a pile of generated files nobody can regenerate. *Generate* rewrites `Core/` but keeps `USER CODE` blocks.
- LLCC68 is a 470 MHz-class part; the 470.5 MHz channel in this project is a Chinese ISM allocation. Check the local band plan before flashing elsewhere.
- +22 dBm is the part's ceiling and only legal in some regions with duty-cycle limits; for bench tests 14 dBm is plenty and avoids receiver saturation at short range.
- Cleared out relative to a raw CubeMX export: build intermediates (`MDK-ARM/RA01SC/`, `*.axf`, `*.hex`, `*.map`), `*.uvguix.*`, `.workbuddy`, and the unused CMSIS packs (`DSP`, `NN`, `RTOS`, `RTOS2`, `Core_A`, `docs`, `Lib`) — 1001 files down to 289.
- `LICENSE` and `NOTICE` are kept from the vendor package; the LoRa driver keeps Semtech's licence headers.
