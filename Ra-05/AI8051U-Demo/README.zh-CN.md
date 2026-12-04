# Ra-05（SX1281，2426 MHz）在 AI8051U 上的 Keil C51 收发

[![English](https://img.shields.io/badge/English-README-green)](README.md)

把仓库里 STM32F103C8T6 那份 demo 移植到 **AI8051U**（8051 内核，Keil C51 工具链）。射频部分整体保留——SX1281 协议层与 HAL 的接口和行为都不变——只重写了平台层（SPI、GPIO、定时器、串口）和 C51 语法层面必须改的地方。`SEND_MODE` 选择发送或接收固件，串口 1 把每个 IRQ 事件打印出来，两块板可以并排对照看。

- 模组：Ra-05（SX1281，2400–2500 MHz）；**Ra-05U 共用这份工程**（软链接），芯片、引脚、代码完全相同，只差天线形式
- 主控：AI8051U，**33.1776 MHz 内部 IRC**（该值必须与 STC-ISP 下载设置一致，见第 6 节）
- 工具链：Keil C51（`Demo.uvproj`，`uAC6=0`；器件沿用模板的 *STC8051U-8Bit Series*，寄存器定义由模板头文件提供，兼容 AI8051U）
- 串口：UART1，默认 **9600-8-N-1**，可切 115200
- 默认射频：2426 MHz，+13 dBm，带宽 1600 kHz，SF10，编码率 4/7，前导码 20，CRC 开，变长包
- 载荷：20 字节缓冲里放 `SendTest_1`，接收端打印 `RX size: 20`
- 资源占用：code 17750 B（64 KB 的 27%），XRAM 1234 B（32 KB 的 3.8%），内部 data 19.2 B

---

## 1. 目录结构

```
AI8051U-Demo/
├── Demo.uvproj                  # Keil C51 工程（源文件组、.\Source\Ra05 包含路径、
│                                #   链接器 RESERVE 0000H-0080H 保护中断向量区）
├── Demo.uvopt                   # 目标/调试选项
├── Source/
│   ├── MCUx51_XSFR_STC8U_8Bit.H # 原厂寄存器定义（未改动）
│   ├── My_Task/main.c           # 应用层：radio_init、演示收发流程、六个回调
│   └── Ra05/                    # 本次移植新增或适配的全部内容
│       ├── ai8051_port.h        # uint8_t/…/bool/NULL、PORT_DISABLE_IRQ 等宏
│       ├── ai8051_bsp.h         # 引脚表（sbit）、主频常量、编译开关
│       ├── ai8051_bsp.c         # SPI1、GPIO、T0 延时、UART1 + putchar、心跳、自检
│       ├── port_int_vec.a51     # P1 口中断向量中转（0x0133H → 0x006BH）
│       ├── radio.h              # Radio API 接口层（原厂原样保留）
│       ├── sx1281.h / sx1281.c  # 协议层（仅做 C51 语法适配）
│       └── sx1281-hal.h / .c    # HAL 层：STM32 标准库调用 → BSP 接口
└── keilkill.bat                 # 清理编译产物
```

所有移植改动处都有 `[移植适配]` / `[适配点]` 注释，被改的文件头部集中说明了适配点。

## 2. 引脚与接线

| AI8051U | 方向 | Ra-05 | 说明 |
| --- | --- | --- | --- |
| P1.7 | 输出 | **SCLK** | 硬件 SPI1 时钟（引脚组 SPI_S1=0 / SPI_S0=0） |
| P1.5 | 输出 | **MOSI** | 硬件 SPI1 数据输出 |
| P1.6 | 输入 | **MISO** | 硬件 SPI1 数据输入，高阻输入 |
| P1.4 | 输出 | **NSS** | 软件片选（SSIG=1，硬件 SS 脚释放为 GPIO） |
| P3.5 | 输出 | **RESET** | 模组复位，低有效，推挽 |
| P3.4 | 输入 | **BUSY** | 高=忙，准双向口，内部弱上拉 |
| P1.0 | 输入 | **DIO1** | 中断输出 1（可选上升沿端口中断） |
| P1.1 | 输入 | DIO2 | 中断输出 2 |
| P1.2 | 输入 | DIO3 | 中断输出 3 |
| P3.x | I/O | UART1 RXD / TXD | 调试串口，**不写 P_SW1**，用复位默认引脚组，见第 8 节 |
| P2.0 | 输出 | 心跳 LED | 可选；原板双路 PC0/PC1 改为单路 |

引脚定义集中在 `Source/Ra05/ai8051_bsp.h` 的 `sbit` 区，硬件接法不同只改这一处，协议层与 HAL 层不用动。

> 只用 DIO1：演示流程靠轮询 IRQ 状态寄存器工作，`RA05_DIO1_IRQ_EN 0` 让 P1 口中断路径不参与编译。改成 1 即切中断驱动（向量中转与 ISR 都已在工程里）。

## 3. 默认射频参数

| 项目 | 取值 | 位置 |
| --- | --- | --- |
| 频率 | 2426 MHz（`2426000000UL`） | `Source/My_Task/main.c` 的 `RF_BL_ADV_CHANNEL_38` |
| 发射功率 | +13 dBm | `TX_OUTPUT_POWER`、`Radio.SetTxParams` |
| 带宽 | 1600 kHz | `LORA_BW_1600` |
| 扩频因子 | SF10 | `LORA_SF10` |
| 编码率 | 4/7 | `LORA_CR_4_7` |
| 前导码 | 20 个符号 | `packetParams.Params.LoRa.PreambleLength` |
| 包格式 | 变长、CRC 开、IQ 正常 | `packetParams` |
| 缓冲 / 载荷长度 | 20 字节 | `BUFFER_SIZE` |
| 发送超时 | 10000 ms（1000 µs 时基） | `TX_TIMEOUT_VALUE` |
| 接收超时 | 每段 0xFFFF tick（约 65.5 s），回调里重新进入 | `SX1281SetRx` |
| 角色 | `SEND_MODE 1` 发送 / `0` 接收 | `SEND_MODE` |

初始化和原厂流程一致，还写了两个 SX1281 补偿寄存器：`0x093C = 0x01`（频偏补偿模式，手册要求固定写 1）、`0x0925`（按 SF 分档补频，SF9…SF12 写 `0x32`）。

## 4. 运行逻辑

`HwInit()` → banner → `Radio.Init(&Callbacks)` → `Radio.SetRegulatorMode(USE_DCDC)` → `radio_init()` → 读固件版本 → `SetDioIrqParams` → 首次 `SendPayload` → `while (1)` 轮询 `Radio.GetIrqStatus()` 并调 `SX1281ProcessIrqs()`。

发送固件：先发 `SendTest_1`，每次 `OnTxDone` 重发同一载荷，`OnTxTimeout` 改发 `12345`。接收固件：以 0xFFFF tick 的窗口进入接收，`OnRxDone` 打印 `RX size` 和载荷后重新进入接收，`OnRxTimeout`、`OnRxError` 同样重新进入。

两处 8051 特有的调用细节：C51 不支持参数超过 7 字节的间接调用（报 **C212**），所以三个带结构体参数的接口（`SetRx`、`SetDioIrqParams`、`SendPayload`）改成直接调用 `SX1281SetRx` / `SX1281SetDioIrqParams` / `SX1281SendPayload`，`Radio` 函数指针接口本身仍完整保留；`(TickTime_t){...}` 复合字面量 C89 不支持，改成局部变量逐字段赋值。

## 5. 移植改了什么

| # | 原工程写法 | C51 问题 | 适配方案 | 涉及文件 |
| --- | --- | --- | --- | --- |
| 1 | 变量名 `code` / `data` | C51 保留字 | 改名 `lineCode` / `uartData` / `regData` | `sx1281.c`、`sx1281-hal.c`、`ai8051_bsp.c` |
| 2 | `(TickTime_t){...}` | C99 复合字面量 | 局部变量逐字段赋值 | `main.c` |
| 3 | 经函数指针调用 `Radio.SetRx/SetDioIrqParams/SendPayload` | C212，参数超 7 字节 | 直接调用同实现函数 | `main.c` |
| 4 | `for (int i = 0; …)` | C90 不允许循环内声明 | 变量声明外提 | `sx1281.c` 等 |
| 5 | `TickTime_t.Step` 用枚举 | 结构体体积超限，加剧 C212 | 改 `uint8_t`（枚举值均 ≤255） | `sx1281.h` |
| 6 | STM32 `printf` 重定向 | C51 需要 `putchar()` | BSP 里实现 `putchar()` 走 UART1 | `ai8051_bsp.c` |
| 7 | P1 口中断号为 38 | Keil C51 只映射 0…31（向量 < 0x0100H） | `port_int_vec.a51` 在 0x0133H 放 `LJMP 006BH`，ISR 声明为中断号 13；默认轮询路径不使能 | `port_int_vec.a51`、`ai8051_bsp.c` |
| 8 | 普通代码段可能落进 0x0000–0x0080 | 覆盖中断向量区 | 链接器 `RESERVE (0000H-0080H)` | `Demo.uvproj` |
| 9 | 原工程笔误 `SX120HalWakeup` | 无法解析 | 更正为 `SX1281HalWakeup` | `sx1281-hal.c` |

没有功能性裁剪：`Radio` 全部接口、IRQ 分发器、六个应用回调都在。`SX1281GetFrequencyError()` 保留 `double` 实现，C51 按 32 位 IEEE-754 处理并自动链入 `C51FPL.LIB`（约 2–3 KB），该 API 在演示流程里没用到，需要省空间可整函数删除。

## 6. 编译与烧录

1. 用 **Keil C51**（V5.x，C51 工具链，`uAC6=0`）打开 `Demo.uvproj`。
2. *Project → Rebuild all target files*，预期 **0 错误**；`L16`（未被调用的段）提示来自特意保留的完整 API，属正常。产物 `Objects/STC8U_Demo.hex`。
3. STC-ISP：器件选 **AI8051U**（列表里对应 34K64 那一条），内部时钟 **33.1776 MHz**，加载 hex 后给板上电。主频是硬约束——波特率、延时、超时阈值全部由 `ai8051_bsp.h` 的 `F_SYSCLK = 33177600UL` 推导。
4. 串口助手：默认 **9600-8-N-1**（`UART1_BAUD_9600 1`）；改成 `0` 重编译即 115200（`TH1 = 0xF7` / `TH2 = 0xFFB8`）。

若 IDE 报缺少 C51 工具链，命令行构建与 GUI 等价，上面的资源数字就是命令行构建复核出来的。

## 7. 预期输出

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

发送固件持续打印 `<>>>>>>>>OnTxDone`；接收固件打印 `<>>>>>>>>OnRxDone,Order number: n`、`RX size: 20, data: SendTest_1`。输出停在哪一行，就是哪一步没过。

![收发串口日志 —— AI8051U 实测](../../Assets/AI8051U-Demo/txrx-serial-log.png)

*`Ra-05/AI8051U-Demo`（AI8051U，9600 波特率）：左发送、右接收，2426 MHz 台面距离实测。*

## 8. 串口上电无输出这件事（先看这里，别先怀疑硬件）

第一次烧录完全没输出。根因已对手册核实：`AUXR` 复位值里 `S1BRT = 1`，即串口 1 的波特率源默认是**定时器 2**（手册 19.4.4），而 T1 方案里 T2 既没配置也没启动。没有波特率时钟，`TI` 永不置位，`putchar()` 的 `while (!TI)` 死等，程序卡死在第一个 `printf`。两处修改：

1. 波特率源改成显式指定——T1 方式 2（`UART1_BAUD_SRC_T1 = 1`，`AUXR &= ~S1BRT`）或 T2（`= 0`，`AUXR |= S1BRT | T2x12 | T2R`）。不要让 `S1BRT` 停在复位值上碰运气。
2. `putchar()` 加 50 ms 软件超时（`PUTCHAR_TIMEOUT_LOOPS`，32 位计数——16 位会回绕导致永不超时），超时置粘滞错误标志后返回，不再假死。

`P_SW1` 是**故意不写**的：按 STC8H 映射写 `S1_S0`（"组 01"）会把串口 1 挪走，导致 P3.6/P3.7 完全没输出；而原厂示例 0102 同样不写 `P_SW1`，实测在 P3.6/P3.7 有输出。所以现在用的是复位默认引脚组，但"默认组究竟是 P3.0/P3.1（自检文本这么写的）还是 P3.6/P3.7（实测这么显示的）"还没有官方原文定论。收不到就先拿示波器把这两组都测一遍，再回头怀疑代码。

顺手加的诊断：上电先快闪 3 次 LED（不依赖串口，证明 MCU 在跑）、P2.0 约 500 ms 心跳（串口出错时切 125 ms 快闪）、`[UART1] RX echo:` 接收回显、每 1000 次循环最多打一条 `TX TIMEOUT occurred` 防刷屏。

## 9. 常见问题

| 现象 | 判断 | 处理 |
| --- | --- | --- |
| 串口乱码、心跳正常 | 主频设定不一致 | STC-ISP 内部时钟必须是 33.1776 MHz，与 `F_SYSCLK` 对上 |
| 无输出但上电快闪 3 次可见 | MCU 正常，只是串口通道不对 | 试 115200、交换 TX/RX、示波器测 P3.0/P3.1 与 P3.6/P3.7 |
| 无输出且不闪 | MCU 没跑起来 | 查供电、复位、是否烧录成功 |
| 自检标记停在某一行 | 初始化卡在该步 | 最后一个 `[UART1]` / `[BSP]` 标记即卡点 |
| 心跳正常但无回显 | 接收链路问题 | 核对 RXD 接线，终端发送以 `\n` 结尾 |
| 间接调用报 `C212` | 函数指针 + 大结构体参数 | 保留直接调用 `SX1281…` 的写法 |
| 链接报 0x0000–0x0080 冲突 | 中断向量区被占 | 保留 `RESERVE (0000H-0080H)` |
| 通一次就没动静 | 回调里没有重新收发 | `OnTxDone` / `OnRxTimeout` / `OnRxError` 必须重新下发 |

## 10. 说明

- 与 STM32 版行为一致：射频参数、载荷、回调集合都相同，只换平台层和 C51 语法，没有功能性裁剪。
- SPI 速率 SYSCLK/4 = 8.29 MHz（`SPCTL = 0xD0`，模式 0，MSB 先行，软件 NSS），SX1281 上限 18 MHz，余量够。飞线长时把 SPR1/SPR0 改成 /8 或 /16。
- 复位时序不能省：NSS 先拉高再给复位脉冲，`HwInit()` 已按此实现。
- `BUSY`（P3.4）必须接上，每条命令前都要等它释放。
- 2.4 GHz、+13 dBm 使用请遵守当地法规，量产前确认天线匹配。
- 资源余量大（实测 17750 B code / 1234 B XRAM / 19.2 B data），后续加组网、低功耗或 AT 命令框架都够。
- Ra-05U 用户无需任何改动：两款模组同为 SX1281、引脚功能一致，只差天线（板载 vs IPEX 1 代座子）。
