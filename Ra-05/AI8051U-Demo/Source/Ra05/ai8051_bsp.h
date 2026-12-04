/*
 * ai8051_bsp.h
 * ---------------------------------------------------------------------------
 *  AI8051U 硬件驱动层接口 (替代 HW-SPL: hw-gpio/hw-spi/hw-uart/delay)
 * 引脚分配 (AI8051U  →  Ra-05 模组):
 *   P1.7  SCLK   (硬件SPI1, SPI_S1=0/SPI_S0=0)
 *   P1.6  MISO   (硬件SPI1, 输入)
 *   P1.5  MOSI   (硬件SPI1)
 *   P1.4  NSS    (软件GPIO控制, SSIG=1时/SS引脚释放为GPIO)
 *   P3.5  RESET  (推挽输出)
 *   P3.4  BUSY   (输入, 准双向口内部弱上拉)
 *   P1.0  DIO1   (输入, 可选上升沿端口中断)
 *   P1.1  DIO2   (输入)
 *   P1.2  DIO3   (输入)
 *   P3.x  UART1 RXD (调试串口, 不写 P_SW1, 用复位默认引脚组; 自检标记按 P3.0 打印)
 *   P3.x  UART1 TXD (调试串口, 默认 9600-8-N-1, UART1_BAUD_9600=0 切 115200)
 * ---------------------------------------------------------------------------
 */
#ifndef __AI8051_BSP_H__
#define __AI8051_BSP_H__

#include "..\MCUx51_XSFR_STC8U_8Bit.H"
#include "ai8051_port.h"

/* ================= 引脚定义 (sbit) ================= */
sbit RA05_NSS     = P1^4;      /* 片选, 低有效, 软件控制            */
sbit RA05_RESET   = P3^5;      /* 复位, 低有效                      */
sbit RA05_BUSY    = P3^4;      /* 忙标志输入, 高=忙                 */
sbit RA05_DIO1    = P1^0;      /* 中断输出1                         */
sbit RA05_DIO2    = P1^1;      /* 中断输出2                         */
sbit RA05_DIO3    = P1^2;      /* 中断输出3                         */
sbit RA05_LED     = P2^0;      /* 心跳LED(可选, 改用P2.0)           */

/*  UART1 调试串口: 使用复位默认引脚组(不写 P_SW1),
   实证推断为 P3.6(RXD)/P3.7(TXD) —— 用户板运行串口示例0102(未写 P_SW1)
   在 P3.6/P3.7 有输出即实证。P_SW1 官方映射原文未核实(见
   检索缺失项), 以用户实证示例为最高依据。 */

/* DIO1 是否使用 Ai8051 端口中断 (1=中断模式需配合 port_int_vec.a51;
   0=轮询模式, 主循环行为一致) */
#define RA05_DIO1_IRQ_EN       0

/*  串口1波特率源编译开关: 0=T2默认(与示例实证一致, 手册19.4.4);
   1=T1备选(实测证伪后保留为编译开关) */
#define UART1_BAUD_SRC_T1       1

/*  波特率档位开关: 1=9600bps(与示例完全一致, 先验证);
   0=115200bps(最终目标). 仅改此宏即可切换 */
#define UART1_BAUD_9600         1

/* ================= 主频常量区 [新增] =================
   单点声明: 全工程唯一主频来源, 引用 ai8051_port.h 的 AI8051_SYS_CLK_HZ。
   [烧录约束] 该值必须与 STC-ISP 下载时"内部时钟频率"选项(33.1776MHz)一致,
   不一致则所有推导值(波特率/延时/超时)失真 → 串口乱码或无输出。
   修改主频只改此一处, 下方推导值自动同步。 */
#define F_SYSCLK                AI8051_SYS_CLK_HZ   /* 33177600UL */

/*  波特率目标值: 由 UART1_BAUD_9600 编译开关决定
   9600 档与示例实证一致(先验证); 115200 为最终目标 */
#if UART1_BAUD_9600
#define UART1_BAUD              9600UL
#else
#define UART1_BAUD              115200UL
#endif

/* T1 方式2(8位自动重载) 波特率源重装值(1T模式):
   重载值 = 256 - (SYSclk/波特率 + 16)/32  (四舍五入写法, AI8051U手册17.7.15/19.4.6)
   33.1776MHz@115200: 256-(288+16)/32 = 256-9 = 247 = 0xF7, 误差0% */
#define T1_RELOAD_115200        (256UL - (F_SYSCLK / UART1_BAUD + 16UL) / 32UL)

/*  T2 16位自动重载 波特率源重装值(1T模式, 默认方案):
   重载值 = 65536 - SYSclk/4/波特率  (AI8051U手册19.4.6)
   115200: 65536-72 = 65464 = 0xFFB8; 9600: 65536-863 = 0xFCA0 (误差均0%) */
#define T2_RELOAD_115200        (65536UL - F_SYSCLK / 4UL / UART1_BAUD)
#define T2_RELOAD_9600          (65536UL - F_SYSCLK / 4UL / 9600UL)

/*  T1 方式2 9600bps 重装值(1T, T1备选方案用):
   256 - SYSclk/32/9600 = 256-108 = 148 = 0x94 */
#define T1_RELOAD_9600          (256UL - F_SYSCLK / 32UL / 9600UL)

/* T0 16位自动重载 1ms 重装值(1T模式, Delay用):
   重载值 = 65536 - SYSclk/1000 (四舍五入): 65536-33178 = 32358 = 0x7E66 */
#define T0_RELOAD_1MS           (65536UL - (F_SYSCLK + 500UL) / 1000UL)

/* Delay_us 每1us时钟数: 33177600/1000000 = 33 */
#define DELAY_US_TICKS          (F_SYSCLK / 1000000UL)

/* putchar 超时阈值(ms): 波特率时钟无效时TI永不置位, 超时退出防卡死。
   正常发送单字节约87us, 50ms阈值余量>500倍, 对估计精度不敏感 */
#define PUTCHAR_TIMEOUT_MS      50

/* putchar 超时软件循环上限:
   [关键平台点] 50ms×33177.6时钟/8时钟(单循环最快开销估计: 检测TI+递减+跳转)
   = 207360 次, 超出 C51 unsigned int(16位, 上限65535) → 
   计数变量必须用 unsigned long(32位, 见putchar实现), 否则16位截断回绕
   导致超时阈值严重失真(可能死循环回绕不超时) */
#define PUTCHAR_TIMEOUT_LOOPS   (PUTCHAR_TIMEOUT_MS * (F_SYSCLK / 1000UL) / 8UL)

/* LED 心跳周期: 主循环每迭代≥1ms, 500次≈500ms翻转一次 */
#define HEARTBEAT_PERIOD_MS     500


/* ================= 硬件初始化 ================= */
void HwInit(void);              /* 等价 HwInit(): GPIO/SPI/UART/定时器 */

/* ================= GPIO (等价 GpioWrite/GpioRead) ================= */
#define GPIO_WRITE(pin, val)    ((pin) = (val))
#define GPIO_READ(pin)          ((pin) ? 1 : 0)

/* ================= 延时 (等价 SysTick 实现) ================= */
void Delay_us(uint16_t us);
void Delay_ms(uint16_t ms);
void Delay_s(uint16_t s);

/* ================= SPI1 主机 (等价 SpiInOut/SpiIn) ================= */
void    SpiInit(void);
void    SpiInOut(uint8_t *txBuffer, uint8_t *rxBuffer, uint16_t size);
void    SpiIn(uint8_t *txBuffer, uint16_t size);
uint8_t SpiInOutByte(uint8_t out);      /* 单字节全双工收发 */

/* ================= UART1 调试口 (等价 hw-uart) ================= */
void UartInit(void);

/* UART1 接收缓冲 (一致: 行缓存, 收到'\n'置标志) */
#define AT_UART_MX_RX_LEN       32
extern uint8_t  uart1_rxBuf[AT_UART_MX_RX_LEN];
extern uint8_t  uart1_rxLen;
extern volatile bool uart1_flagCmdParse;    /* 1=收到一行命令待处理 */

/* ================= 观测诊断 [新增] ================= */
void BSP_HeartbeatTask(void);   /* LED心跳(P0.0): 主循环每迭代调用, 500ms翻转; 串口错误时快闪 */
void BSP_UartPollTask(void);    /* 串口诊断轮询: 接收回显 + 发送错误限频输出(主循环调用) */
void BSP_SetUartTxError(void);  /* 置串口1发送错误标志(putchar超时路径调用, 保持至复位) */
bit  BSP_GetUartTxError(void);  /* 读串口1发送错误标志(只读, 8051位操作原子) */

#endif /* __AI8051_BSP_H__ */
