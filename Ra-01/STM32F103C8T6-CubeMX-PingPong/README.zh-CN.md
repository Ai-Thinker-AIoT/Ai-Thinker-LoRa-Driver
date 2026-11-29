# Ra-01（SX1278，470 MHz）在 STM32F103C8T6 上的 CubeMX PING/PONG

[![English](https://img.shields.io/badge/English-README-green)](README.md)

用 **STM32CubeMX** 从空工程生成的 HAL 项目（不是标准库），配 Semtech `sx1276` 驱动，做自动主从的 PING/PONG 互发、串口打印 RSSI/SNR。与仓库里其他原厂样例不同，这份工程从时钟树到 NVIC 都能在 CubeMX 里重新生成和核对；下面这份 README 就是完整配方——从空工程一路到串口出字。

- 模组：Ra-01（SX1278）
- 主控：STM32F103C8T6，HSE 8 MHz → 72 MHz
- 工程：Keil MDK，`MDK-ARM/RA01.uvprojx`，器件 `STM32F103C8`
- 串口：USART1 = PA9（TX）/ PA10（RX），115200-8-N-1
- 默认射频：470 MHz，+20 dBm，带宽 125 kHz，SF7，编码率 4/5
- 帧内容：4 字节 ASCII `PING` / `PONG`

---

## 1. 目录结构

```
STM32F103C8T6-CubeMX-PingPong/
├── Core/                  # main.c（PING/PONG 状态机）、stm32f1xx_it.c、MSP、时钟
├── Drivers/               # STM32F1xx HAL + CMSIS（已裁剪为 Core/Device/Include）
├── HAL/                   # sx1276-board.c/.h —— SPI1、RESET、NSS、DIO、TCXO
├── radio/
│   ├── sx1276/            # sx1276.c/.h + FSK / LoRa 寄存器头文件
│   └── radio.h            # Radio.Init / SetChannel / Send / Rx / Sleep
├── MDK-ARM/               # RA01.uvprojx、启动文件、RTE
├── Docs/img/              # 下文逐步配置的 CubeMX 截图
├── RA01.ioc               # CubeMX 工程，打开可重新生成 HAL 骨架
├── .mxproject
└── keilkill.bat           # 清理编译产物
```

## 2. 引脚与接线

| 信号 | STM32F103C8T6 | 说明 |
| --- | --- | --- |
| NSS | PA4 | GPIO_Output，软件片选 |
| SCK / MISO / MOSI | PA5 / PA6 / PA7 | SPI1（CPOL High、CPHA 2Edge） |
| RESET | PB10 | GPIO_Output，低电平复位 |
| DIO0 | PB0 | EXTI0，TxDone / RxDone |
| DIO1 | PB1 | EXTI1，RxTimeout / CadDone |
| USART1 TX / RX | PA9 / PA10 | 接 USB-TTL：RXD / TXD，115200-8-N-1 |
| SWD | PA13 / PA14 | 接 ST-LINK：SWDIO / SWCLK |

模组侧全部 3.3 V；NSS 必须配成普通 GPIO 输出而不是硬件片选——一次寄存器访问是「地址 + 数据」两个字节，片选要跨这两字节保持有效。

双板测试需要：Ra-01 × 2、STM32F103C8T6 板 × 2、USB-TTL（3.3 V）× 2、ST-LINK × 2，杜邦线与数据线若干。

## 3. 默认射频参数

| 项目 | 取值 | 位置 |
| --- | --- | --- |
| 频率 | 470 MHz（`470000000`） | `Core/Src/main.c` 的 `Radio.SetChannel()` |
| 调制 | LoRa | `Radio.SetTxConfig()` / `SetRxConfig()` |
| 带宽 | 125 kHz（参数 `0`） | 同上 |
| 扩频因子 | SF7 | 同上 |
| 编码率 | 4/5（参数 `1`） | 同上 |
| 前导码 | 8 个符号 | 同上 |
| 发射功率 | +20 dBm（PA_BOOST） | `SetTxConfig` |
| CRC / 报文头 | CRC 开、显式报文头 | `SetTxConfig` |
| 载荷 | 4 字节 ASCII（`PING` / `PONG`） | `Radio.Send(Buffer, 4)` |
| 接收窗口 | 1000 ms | `Radio.Rx(1000)` |

## 4. 运行逻辑

1. 两块板都以 `isMaster = true` 启动，立刻 `Radio.Rx(1000)`。
2. 还是主机的那块板先收到 `PING`，就把自己降级为从机（`isMaster = false`），无需人工指定主从。
3. 主机：发 `PING`，收到 `PONG` 后等 1 s 再发下一帧；从机：收到 `PING` 后 10 ms 回 `PONG`，随后重新进入接收。
4. 每帧接收打印 `Received! RSSI:-12x SNR:-x`，每次发送打印 `Sent OK!`；超时走 `RX_TIMEOUT / RX_ERROR / TX_TIMEOUT` 分支并自动重新接收。

## 5. 从空 CubeMX 工程搭起来

### 5.1 选型与时钟

新建工程，选择 **STM32F103C8Tx** 为核心，让 CubeMX 自动下载对应的 HAL 库文件包（F1 v1.8.x）。

![选择芯片](Docs/img/01-cubemx-mcu-selection.png)

时钟树：HSE 8 MHz（板载晶振）→ PLL ×9 → SYSCLK 72 MHz，AHB /1，APB1 /2（36 MHz），APB2 /1（72 MHz）。

![时钟树](Docs/img/09-clock.png)

### 5.2 逐个外设

**GPIO** —— 四个引脚：

| 引脚 | 模式 | Label |
| --- | --- | --- |
| PA4 | GPIO_Output | SX1278_NSS |
| PB10 | GPIO_Output | SX1278_RST |
| PB0 | GPIO_EXTI0 | SX1278_DIO0 |
| PB1 | GPIO_EXTI1 | SX1278_DIO1 |

![GPIO](Docs/img/02-gpio.png)

**RCC** —— HSE 选 Crystal/Ceramic Resonator。

![RCC](Docs/img/03-rcc.png)

**TIM3** —— 射频超时的时基：内部时钟、PSC 71（1 µs 计数）。本工程共用一个定时器，正式产品应给射频单独一个定时器，或改用软件定时器，避免应用层耗时把空中超时拉长。

![TIM3](Docs/img/04-tim3.png)

**SYS** —— Debug 选 Serial Wire，Timebase 选 SysTick。

![SYS](Docs/img/05-sys-debug.png)

**SPI1** —— Full-Duplex Master、8 bit、**CPOL = High，CPHA = 2Edge**、预分频 /8（约 9 MHz）、NSS 选 Disable（软件片选）、MSB 先行。

![SPI1](Docs/img/06-spi1.png)

**USART1** —— Asynchronous，115200-8-N-1，无硬件流控。

![USART1](Docs/img/07-usart1.png)

**NVIC** —— 打开 EXTI0、EXTI1（对应 DIO0/DIO1）与 TIM3 全局中断。

![NVIC](Docs/img/08-nvic.png)

工具链选 **MDK-ARM V5** 生成工程。

## 6. 移植 SX1276 驱动

原厂示例基于标准库，板级层要按 HAL 改写。需要复制进工程的驱动文件：

| 源文件 | 作用 |
| --- | --- |
| `radio/radio.h` | 通用无线电接口（Init / SetChannel / Send / Rx / Sleep） |
| `radio/sx1276/sx1276.h` | SX1276 驱动头文件 |
| `radio/sx1276/sx1276.c` | 驱动核心（LoRa / FSK / OOK / CAD） |
| `radio/sx1276/sx1276Regs-Fsk.h` | FSK 寄存器定义 |
| `radio/sx1276/sx1276Regs-LoRa.h` | LoRa 寄存器定义 |
| `HAL/sx1276-board.h` | 模组头文件 |
| `HAL/sx1276-board.c` | 模组板级入口（SPI、复位、DIO、TCXO） |

### 6.1 `HAL/sx1276-board.h`

```c
#include "main.h"                      // 引脚宏由 CubeMX 生成

uint8_t Sx1276SpiInOut(uint8_t data);  // HAL 的 SPI 收发是 uint8_t，不是 uint16_t
```

### 6.2 `HAL/sx1276-board.c`

CubeMX 已经初始化 GPIO，删掉代码里的引脚 define，改为引用全局句柄：

```c
extern TIM_HandleTypeDef htim3;
extern SPI_HandleTypeDef hspi1;

void SX1276DelayMs(uint32_t delayMs)
{
  HAL_Delay(delayMs);                  // 用 HAL 自带延时，不再引用 delay.h
}

void SX1276IoInit(void)
{
  /* 空函数：SPI1 与 GPIO 已由 CubeMX 初始化 */
}

void SX1276IoIrqInit(DioIrqHandler **irqHandlers)
{
  g_irqHandlers = irqHandlers;         // 保留二级指针，中断里要用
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

原 `TIM3_Int_Init` / `TIM_Cmd` 的启停换成 HAL 调用：

```c
/* 启动 */
uint32_t arr = (timeoutMs * 10) - 1;
__HAL_TIM_SET_AUTORELOAD(&htim3, arr);
__HAL_TIM_SET_COUNTER(&htim3, 0);
HAL_TIM_Base_Start_IT(&htim3);

/* 停止 */
HAL_TIM_Base_Stop_IT(&htim3);
```

### 6.3 `Core/Src/stm32f1xx_it.c`

删掉标准库版本的 `EXTI0_IRQHandler`、`EXTI1_IRQHandler`、`TIM3_Int_Init`，把两路 DIO 转给驱动的回调表：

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

> 原厂示例里建立 `g_irqHandlers` 的代码曾被注释掉，这是「收发全部超时」的常见根因，移植时务必保留这行赋值。

## 7. 用例构建（`Core/Src/main.c`）

先补头文件与 `printf` 重定向，并在 Keil 的 *Options for Target → Target* 勾选 **Use MicroLIB**：

![勾选 Use MicroLIB](Docs/img/10-use-microlib.png)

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

状态定义与全局变量：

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

模组参数初始化——两块板必须完全一致，否则互相「听不见」：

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

回调与定时器钩子：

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

主循环——回帧逻辑与主机 1 s 节奏：

```c
switch (State) {
  case RX:
    printf("Received! RSSI:%d SNR:%d\r\n", RssiValue, SnrValue);
    if (isMaster) {
      if (strncmp((char *)Buffer, "PING", 4) == 0) {
        isMaster = false;                 // 发现对面也是主机，自己降级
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

## 8. 编译、烧录与预期输出

1. 打开 `MDK-ARM/RA01.uvprojx`，Target `RA01`，器件 `STM32F103C8`。
2. 勾选 **Use MicroLIB**；`printf` 从 `huart1`（PA9/PA10）输出。
3. 设备 A 保持 `isMaster = true`；设备 B 可以同样保持 `true`（自动选举会有一台降级），也可以直接改成 `false`。
4. SWD 烧录两块板，复位，串口助手 115200-8-N-1。

预期：主机打印 `PING received, send PING in 1s`、`Sent OK!`；从机打印 `PING received, reply PONG`、`Sent OK!`；近距离台面 RSSI 约 -12x dBm。双板实测截图放在仓库根目录的 [`Assets/CubeMX-PingPong`](../../../Assets/CubeMX-PingPong/)。

> ARM Compiler 5（AC5）工程；只有 AC6 的机器需在 Keil 里切换目标编译器。

## 9. 常见问题

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| DIO0/DIO1 中断触发了，LoRa 没反应 | `g_irqHandlers` 没有正确赋值 | `SX1276IoIrqInit()` 里必须 `g_irqHandlers = irqHandlers;`，`stm32f1xx_it.c` 里 `extern` 声明 |
| 初始化失败，读 `RegVersion`（0x42）不是 0x12 | SPI 模式或片选不对 | CPOL = High、CPHA = 2Edge；NSS 设成 GPIO_Output，手动在两字节前后拉低/拉高 |
| 从机收不到数据 | 收发参数不一致 | 逐项核对频率、带宽、扩频因子、编码率、前导码、CRC、IQ 反转、同步字（0x1424） |
| 串口不打印 | 没勾 Use MicroLIB、波特率不一致、接错串口 | 勾 **Use MicroLIB**，两端 115200，`fputc` 用实际接线的那路 UART |
| 第一次通一次，之后没反应 | `Radio.Sleep()` 后没有重新进入接收 | 每次发送后在 `TX` 分支调用 `Radio.Rx(1000)`，超时分支也要回到接收 |
| 近距离频繁 `RX Timeout/Error` | +20 dBm 与短间距导致接收机饱和 | 拉远一点，台面测试把功率降到 10–14 dBm |

## 10. 说明

- 刻意保留 `RA01.ioc`：没有它这份工程只是一堆无法再生的生成文件。用 CubeMX 打开再点 *Generate* 会重写 `Core/`，但 `USER CODE` 段内的代码不会被覆盖。
- 470 MHz 是国内 ISM 频段，境外使用前先确认当地频段规划，`SetChannel()` 不会替你拦越界频点。
- 相对 CubeMX 原始导出清掉了：编译中间件（`MDK-ARM/RA01/`、`*.axf`、`*.hex`、`*.map`）、`*.uvguix.*`、`.workbuddy`，以及用不到的 CMSIS 包（`DSP`、`NN`、`RTOS`、`RTOS2`、`Core_A`、`docs`、`Lib`），文件数从 921 降到 287，功能不变。
- 近距离台面 +20 dBm 测到的 -12x dBm 只说明「通上了」，不代表链路预算；测有效距离时把两块板拉开，天线必须接好。
- 868 MHz 版本在 `Ra-01H/`，它除了频点还改了打印串口和 DIO 分发方式，跨模组抄参数前先看它的 README。
