# Ra-01SC（LLCC68，470.5 MHz）在 STM32F103C8T6 上的 CubeMX 收发

[![English](https://img.shields.io/badge/English-README-green)](README.md)

用 **STM32CubeMX** 从空工程生成的 HAL 项目（不是标准库），配 LLCC68 / SX126x 驱动：一块板烧发送固件，每秒发一次 `TEST`；另一块烧接收固件，打印长度、RSSI、SNR 和数据。与仓库里其他原厂样例不同，这份工程引脚、时钟、SPI、USART1、TIM3、NVIC 全部由 `.ioc` 定义，能重新生成和核对；下面就是完整配方。

- 模组：Ra-01SC（射频芯片 LLCC68，属于 Semtech SX126x 家族）
- 主控：STM32F103C8T6，HSE 8 MHz → 72 MHz
- 工程：Keil MDK，`MDK-ARM/RA01SC.uvprojx`，器件 `STM32F103C8`
- 串口：USART1 = PA9（TX）/ PA10（RX），115200-8-N-1
- 默认射频：470.5 MHz，+22 dBm，带宽 125 kHz，SF9，编码率 4/5，前导码 8，CRC 开
- 载荷：ASCII `TEST`（含结尾 `\0`，共 5 字节）

---

## 1. 目录结构

```
STM32F103C8T6-CubeMX-PingPong/
├── Core/                  # main.c（收发用例）、stm32f1xx_it.c（EXTI1 + TIM3）、MSP、时钟
├── Drivers/               # STM32F1xx HAL + CMSIS（已裁剪为 Core/Device/Include）
├── HAL/                   # LLCC68STM32F103-board.c —— SPI1、NSS、RESET、BUSY、DIO1、软定时器
├── radio/
│   ├── llcc68/            # llcc68.c/.h（芯片驱动）+ radio.c（Radio API 封装）
│   ├── llcc68-board.h     # 板级头文件，软定时器状态
│   └── radio.h            # Radio.Init / SetChannel / Send / Rx / Standby / IrqProcess
├── MDK-ARM/               # RA01SC.uvprojx、启动文件、RTE
├── Docs/img/              # 下文逐步配置的 CubeMX 截图
├── RA01SC.ioc             # CubeMX 工程，打开可重新生成 HAL 骨架
├── .mxproject
├── LICENSE / NOTICE
└── keilkill.bat           # 清理编译产物
```

## 2. 引脚与接线

| 信号 | STM32F103C8T6 | 说明 |
| --- | --- | --- |
| NSS | PA4 | GPIO_Output，软件片选 |
| SCK / MISO / MOSI | PA5 / PA6 / PA7 | SPI1，CPOL Low、CPHA 1Edge |
| BUSY | PA0 | GPIO_Input，上拉——SX126x 系列 BUSY 为高时拒绝 SPI 访问 |
| DIO1 | PB1 | GPIO_EXTI1，上升沿，下拉 |
| RESET | PB14 | GPIO_Output，低电平复位 |
| USART1 TX / RX | PA9 / PA10 | 接 USB-TTL 的 RXD / TXD，115200-8-N-1 |
| SWD | PA13 / PA14 | 接 ST-LINK 的 SWDIO / SWCLK |

一套双板测试需要：Ra-01SC × 2、STM32F103C8T6 板 × 2、USB-TTL（3.3 V）× 2、ST-LINK × 2，杜邦线若干。

> SX126x 家族与 SX127x 有三处关键差别：**每次 SPI 访问前必须先等 BUSY 拉低**；只有 DIO1，没有独立的 DIO0；复位时序也更长。漏掉 BUSY 等待，就是「初始化失败、读版本号 0x00」的最常见原因。

## 3. 默认射频参数

| 项目 | 取值 | 位置 |
| --- | --- | --- |
| 频率 | 470.5 MHz（`470500000`） | `Core/Src/main.c` 的 `LORA_FRE` |
| 发射功率 | +22 dBm | `LORA_TX_OUTPUT_POWER`、`SetTxConfig` 第 2 个参数 |
| 带宽 | 125 kHz（参数 `0`） | `LORA_BANDWIDTH` |
| 扩频因子 | SF9 | `LORA_SPREADING_FACTOR` |
| 编码率 | 4/5（参数 `1`） | `LORA_CODINGRATE` |
| 前导码 | 8 个符号 | `LORA_PREAMBLE_LENGTH` |
| 接收超时 | 5000 ms | `LORA_RX_TIMEOUT_VALUE` |
| 角色 | `LORA_MODE 1` 发送 / `0` 接收 | `LORA_MODE` |
| 载荷 | `TEST` + `\0`（5 字节） | `sendData` / `strlen(sendData) + 1` |

`LORA_MODE` 是编译期开关：一块板烧 `1`，另一块烧 `0`。两块板的射频参数必须完全一致，否则收不到。

## 4. 运行逻辑

发送端：`LLCC68ResetInit()` → `LLCC68TimerInit()` → `Radio.Init()` → `SetChannel(470500000)` → `SetTxConfig()` → `Radio.Send("TEST", 5)`；`onTxDone` 里 `Radio.Standby()` 后等 1 s 再发，`onTxTimeout` 立即重发。

接收端：同样的初始化，`SetRxConfig()` 后 `Radio.Rx(5000)`；`onRxDone` 打印长度 / RSSI / SNR / 数据并重新进入接收，`onRxTimeout`、`onRxError` 同样重新接收。

两端主循环都是 `while (1) { Radio.IrqProcess(); }`：DIO1 只由 EXTI 中断锁存，真正的射频状态机在主循环里跑，所以 `IrqProcess()` 不能被长延时阻塞。

## 5. 从空 CubeMX 工程搭起来

### 5.1 选型

新建工程，选择 **STM32F103C8Tx**，让 CubeMX 自动下载对应的 HAL 库文件包（F1 v1.8.x）。

![选择芯片](Docs/img/01-cubemx-mcu-selection.png)

### 5.2 逐个外设

**GPIO** —— 四个引脚，注意上下拉：

| 引脚 | 模式 | Label |
| --- | --- | --- |
| PA0 | GPIO_Input，上拉 | LLCC68_BUSY |
| PA4 | GPIO_Output，推挽，初值高 | LLCC68_NSS |
| PB1 | GPIO_EXTI1，上升沿，下拉 | LLCC68_DIO1 |
| PB14 | GPIO_Output，推挽，初值高 | LLCC68_RST |

![GPIO](Docs/img/02-gpio.png)

**RCC** —— HSE 选 Crystal/Ceramic Resonator。

![RCC](Docs/img/03-rcc.png)

**TIM3** —— 软定时器的 1 ms 时基：内部时钟，PSC 71。本工程收发共用一个定时器，正式产品应给射频单独一个定时器或改用软件定时器。

![TIM3](Docs/img/04-tim3.png)

**SYS** —— Debug 选 Serial Wire，Timebase 选 SysTick。

![SYS](Docs/img/05-sys-debug.png)

**SPI1** —— Full-Duplex Master、8 bit、**CPOL = Low，CPHA = 1Edge**、预分频 /32（1 Mbit/s）、NSS 选 Disable（软件片选）、MSB 先行。LLCC68 的 SPI 最高可到 16 MHz，但 1 Mbit/s 能让 BUSY 轮询有时间窗。

![SPI1](Docs/img/06-spi1.png)

**USART1** —— Asynchronous，115200-8-N-1，无硬件流控。

![USART1](Docs/img/07-usart1.png)

**NVIC** —— 打开 EXTI1 与 TIM3 全局中断，驱动两个都要。

![NVIC](Docs/img/08-nvic.png)

**时钟树** —— HSE 8 MHz → PLL ×9 → 72 MHz，AHB /1，APB1 /2（36 MHz），APB2 /1（72 MHz）。

![时钟树](Docs/img/09-clock.png)

工具链选 **MDK-ARM V5** 生成。

## 6. 移植 LLCC68 驱动

原厂示例基于标准库，板级层要按 HAL 改写。需要复制进工程的驱动文件：

| 源文件 | 作用 |
| --- | --- |
| `radio/radio.h` | 通用无线电接口（Init / SetChannel / Send / Rx / Standby / IrqProcess） |
| `radio/llcc68-board.h` | 板级接口声明 |
| `radio/llcc68/llcc68.h` | 芯片驱动头文件 |
| `radio/llcc68/llcc68.c` | 芯片驱动核心 |
| `radio/llcc68/radio.c` | 射频 API 封装 |
| `HAL/LLCC68STM32F103-board.c` | 模组入口：SPI、NSS、RESET、BUSY、DIO1、软定时器 |

### 6.1 `radio/llcc68-board.h`

原来放在板级 `.c` 里的软定时器状态要挪到头文件，`stm32f1xx_it.c` 才能看到：

```c
typedef struct __softTimer_s
{
    uint8_t  isRun;      /* 0 停止，1 运行 */
    uint32_t delayMs;    /* 多久后唤醒 */
    uint32_t startMs;    /* 开始时间戳 */
} SoftTimer_t;

extern DioIrqHandler *dio1IrqCallback;
extern volatile uint32_t timer_count;
extern SoftTimer_t txTimerHandle;
extern SoftTimer_t rxTimerHandle;
```

### 6.2 `radio/llcc68/llcc68.h`

删掉 `#include "radio.h"`——原厂把两个头文件互相引用，这个循环依赖正是 Keil 报 `Radio...` 类型未定义的原因。

### 6.3 `radio/llcc68/llcc68.c` 与 `radio/llcc68/radio.c`

两个文件都去掉 `delay.h` / `project_config.h`，直接用 `HAL_Delay()`：

```c
//LLCC68DelayMs(1);
HAL_Delay(1);
```

### 6.4 `HAL/LLCC68STM32F103-board.c`

文件头：GPIO 和 SPI 已由 CubeMX 初始化，只需要 `main.h`：

```c
#include "main.h"
//#include "project_config.h"
//#include "delay.h"
//#include "HAL_SPI.h"
```

挪到头文件的变量在这里保留定义：

```c
DioIrqHandler *dio1IrqCallback = NULL;
volatile uint32_t timer_count = 0;
SoftTimer_t txTimerHandle, rxTimerHandle;
```

初始化、复位、BUSY、SPI 全部改为 HAL 调用：

```c
void LLCC68IoInit(void)
{
  /* 空函数：SPI1 与 GPIO 已由 CubeMX 初始化 */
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

删掉标准库版本的 `EXTI1_IRQHandler`、`TIM3_IRQHandler`，按 HAL 重写。TIM3 中断就是软定时器引擎：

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

> `timer_count` 是 `uint32_t`，直接相减本身就能正确跨回卷；原厂版本展开成 `0xFFFFFFFF - start + now` 分支，结果一样但代码更长。

## 7. 用例构建（`Core/Src/main.c`）

先补头文件与 `printf` 重定向，并在 Keil 的 *Options for Target → Target* 勾选 **Use MicroLIB**：

![勾选 Use MicroLIB](Docs/img/10-use-microlib.png)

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

文件顶部配置块：

```c
#define LORA_FRE              470500000
#define LORA_TX_OUTPUT_POWER  22
#define LORA_BANDWIDTH        0
#define LORA_SPREADING_FACTOR 9
#define LORA_CODINGRATE       1
#define LORA_PREAMBLE_LENGTH  8
#define LORA_RX_TIMEOUT_VALUE 5000
#define LORA_MODE             1        /* 1 = 发送，0 = 接收 */

const char *sendData = "TEST";
static RadioEvents_t radioEvents;
```

两端共用的初始化：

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

收发参数，由 `LORA_MODE` 选择：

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

回调——发送端 1 s 后重发，接收端重新进入接收：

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

启动入口：

```c
loraInit();
#if LORA_MODE == 1
loraSend();
#else
loraReceive();
#endif
while (1) { Radio.IrqProcess(); }
```

## 8. 编译、烧录与预期输出

1. 打开 `MDK-ARM/RA01SC.uvprojx`，Target `RA01SC`，器件 `STM32F103C8`；勾选 **Use MicroLIB**。
2. 设备 A 改成 `LORA_MODE 1` 编译烧录；设备 B 改成 `LORA_MODE 0` 编译烧录。
3. 两块板复位，串口助手打开 USART1，115200。

预期：发送端打印 `[TX] Done!`、`Sending again: TEST`，每秒一轮，夹带 `LLCC68SetTxTimerValue(-300)` 之类的驱动日志；接收端打印 `[RX] Done!`、`[RX] Size: 5`、`[RX] RSSI: -112 dBm`、`[RX] SNR: -6 dB`、`[RX] Data: TEST`。

![收发串口打印 —— Ra-01SC CubeMX PingPong](../../Assets/CubeMX-PingPong/txrx-serial-log.png)

*`Ra-01SC/STM32F103C8T6-CubeMX-PingPong`（CubeMX + HAL 重建）：左发送、右接收，470.5 MHz 台面距离实测。*

## 9. 常见问题

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| Keil 报 `Radio...` 类型未定义 | `radio.h` 与 `llcc68.h` 循环引用 | 在 `llcc68.h` 里删掉 `#include "radio.h"`，`main.c` 里保留；确认 *Options → C/C++ → Include Paths* 已包含 `.\radio` 和 `.\radio\llcc68` |
| 初始化失败，版本号读出 0x00 / 0xFF | SPI 模式不对，或没有等 BUSY | CPOL Low、CPHA 1Edge，NSS 设 `GPIO_Output`，每次传输前调用 `LLCC68WaitOnBusy()` |
| 接收端收不到数据 | 收发参数不一致 | 逐项核对频率、带宽、扩频因子、编码率、前导码、CRC、IQ 反转，必须完全相同 |
| 串口不打印 | 没勾 Use MicroLIB、波特率不一致、接错串口 | 勾 **Use MicroLIB**，两端 115200，`fputc` 用实际接线的那路 UART |
| 通一次之后没反应 | TIM3 中断没启动，或回调里没有重新收发 | `LLCC68TimerInit()` 负责启动 TIM3；`onTxDone` / `onRxTimeout` / `onRxError` 必须重新下发 |

## 10. 说明

- 刻意保留 `RA01SC.ioc`：没有它这份工程只是一堆无法再生的生成文件。重新 *Generate* 会重写 `Core/`，但 `USER CODE` 段内代码不被覆盖。
- LLCC68 属于 470 MHz 段器件，本工程用的 470.5 MHz 是国内 ISM 频段；境外使用前确认当地频段规划。
- +22 dBm 是该器件的上限，且部分地区有占空比限制；台面测试用 14 dBm 就够，还能避免接收机饱和。
- 相对 CubeMX 原始导出清掉了：编译中间件（`MDK-ARM/RA01SC/`、`*.axf`、`*.hex`、`*.map`）、`*.uvguix.*`、`.workbuddy`，以及用不到的 CMSIS 包（`DSP`、`NN`、`RTOS`、`RTOS2`、`Core_A`、`docs`、`Lib`），文件数从 1001 降到 289。
- `LICENSE`、`NOTICE` 来自原厂包，随机保留；LoRa 驱动保留 Semtech 的许可声明。
