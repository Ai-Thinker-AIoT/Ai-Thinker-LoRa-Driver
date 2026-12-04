/*
 * ai8051_bsp.c
 * ---------------------------------------------------------------------------
 * 1. SPI:  STM32 SPI1(模式0,MSB,软件NSS) → Ai8051 硬件SPI1
 *          SPCTL = SSIG|SPEN|MSTR (0xD0), CPOL=0/CPHA=0 即模式0, SPR=00
 *          波特率 = SYSCLK/4 = 33.1776MHz/4 = 8.29MHz (SX1281 上限18MHz)
 * 2. GPIO: STM32 推挽/上下拉配置 → Ai8051 PxM0/PxM1 端口模式寄存器
 * 3. 延时: STM32 SysTick → Ai8051 定时器0 (16位自动重载, 1T模式)
 * 4. UART: STM32 USART1 → Ai8051 UART1 + 定时器1 (波特率115200精确无误差)
 * 5. 中断: STM32 EXTI → Ai8051 端口中断(P1口, 中断号38>31,
 *          需借助保留中断号13中转, 见 port_int_vec.a51, 默认关闭用轮询)
 * ---------------------------------------------------------------------------
 */
#include "ai8051_bsp.h"

/* ============================ 延时函数 ============================ */
/* 定时器0: 16位自动重载, 1T计数(33.1776MHz) */

void Delay_us(uint16_t us)
{
    uint16_t left = us;
    uint16_t chunk;
    uint16_t ticks;
    uint16_t reload;

    while(left)
    {
        /* 单次最多1900us, 保证16位计数器不溢出 */
        chunk = (left > 1900u) ? 1900u : left;
        ticks = chunk * DELAY_US_TICKS;         /* 1us ≈ DELAY_US_TICKS 个时钟*/
        reload = (uint16_t)(65536UL - ticks);

        TR0 = 0;
        TH0 = (uint8_t)(reload >> 8);
        TL0 = (uint8_t)(reload & 0xFF);
        TF0 = 0;
        TR0 = 1;
        while(!TF0);
        TR0 = 0;

        left -= chunk;
    }
}

void Delay_ms(uint16_t ms)
{
    /* T0 1ms重装值由主频常量推导(四舍五入):
       65536-(F_SYSCLK+500)/1000 = 65536-33178 = 0x7E66 */
    while(ms--)
    {
        TR0 = 0;
        TH0 = (uint8_t)(T0_RELOAD_1MS >> 8);
        TL0 = (uint8_t)(T0_RELOAD_1MS & 0xFF);
        TF0 = 0;
        TR0 = 1;
        while(!TF0);
        TR0 = 0;
    }
}

void Delay_s(uint16_t s)
{
    while(s--)
    {
        Delay_ms(1000);
    }
}

/* ============================ SPI1 驱动 ============================ */

void SpiInit(void)
{
    /*
     * 硬件SPI1, 引脚组选择 SPI_S1=0/SPI_S0=0:
     *   SS/P1.4, MOSI/P1.5, MISO/P1.6, SCLK/P1.7
     * 模式: CPOL=0(空闲低) + CPHA=0(第一边沿采样) = SPI模式0
     *                DORD=0(MSB先行), SSIG=1(软件NSS), MSTR=1(主机)
     * 速率: SPR1=0/SPR0=0 → SYSCLK/4 = 8.29MHz
     */
    P_SW1 &= ~(SPI_S1 | SPI_S0);            /* 选择P1.4~P1.7引脚组 */

    SPCTL = SSIG | SPEN | MSTR;             /* 0xD0: 模式0主机, /4分频 */
    SPSTAT = SPIF | WCOL;                   /* 写1清除传输完成/冲突标志 */

    /* 端口模式: MOSI/SCLK 推挽输出, MISO 高阻输入, NSS 准双向 */
    P1M1 &= ~0xB0;                          /* P1.4/5/7: M1=0 */
    P1M0 |=  0xB0;                          /* P1.4/5/7: M0=1 推挽 */
    P1M1 |=  0x40;                          /* P1.6: M1=1 */
    P1M0 &= ~0x40;                          /* P1.6: M0=0 高阻输入 */

    RA05_NSS = 1;                          /* 空闲时片选拉高 */
}

uint8_t SpiInOutByte(uint8_t out)
{
    /* STC SPI: 写SPDAT启动传输, SPIF置位表示8bit完成, 写1清零 */
    SPDAT = out;
    while(!(SPSTAT & SPIF));
    SPSTAT = SPIF | WCOL;
    return SPDAT;
}

void SpiInOut(uint8_t *txBuffer, uint8_t *rxBuffer, uint16_t size)
{
    uint16_t i;

    for(i = 0; i < size; i++)
    {
        rxBuffer[i] = SpiInOutByte(txBuffer[i]);
    }
}

void SpiIn(uint8_t *txBuffer, uint16_t size)
{
    uint16_t i;
    uint8_t dummy;

    for(i = 0; i < size; i++)
    {
        dummy = SpiInOutByte(txBuffer[i]);  /* 只发不收, 读SPDAT防溢出 */
    }
    dummy = dummy;                          /* 消除未使用告警*/
}

/* ============================ UART1 调试串口 ============================ */
/* 115200-8-N-1 @33.1776MHz: T1方式2(8位自动重载), 1T(T1x12=1), SMOD=0
   波特率 = 33177600 / 9 / 32 = 115200 (精确无误差, TH1=247=0xF7) */

uint8_t uart1_rxBuf[AT_UART_MX_RX_LEN];
uint8_t uart1_rxLen = 0;
volatile bool uart1_flagCmdParse = false;

/* 全局发送错误标志: C51 bit类型(8051位操作原子, 单写多读无竞态;
   C51无volatile bit, 本标志仅主上下文读写、不跨ISR, 无需volatile)。
   置位后保持至复位(一次性置位不自动清除), 符合"串口通道失效需持续可观测" */
static bit g_uart1TxErr = 0;

void BSP_SetUartTxError(void)
{
    g_uart1TxErr = 1;
}

bit BSP_GetUartTxError(void)
{
    return g_uart1TxErr;
}

void UartInit(void)
{
    /* 配置序: SCON → 波特率源配置 → ES=1 → TRx=1,
       EA 由 HwInit 末尾统一置1 (AI8051U手册15.3), 防止"中断早于配置"竞态 */
    SCON = 0x50;                            /* 方式1(8位UART), REN=1允许接收 */

#if (UART1_BAUD_SRC_T1)
    /* S1BRT=0 选 T1 */
    TMOD &= 0x0F;
    TMOD |= 0x20;                           /* T1 方式2: 8位自动重载 */
    AUXR |= T1x12;                          /* T1 1T模式 */
    AUXR &= ~S1BRT;                         /* 波特率源 = T1 */
    PCON &= ~SMOD;                          /* SMOD=0 */
#if UART1_BAUD_9600
    TH1 = T1_RELOAD_9600;                   /* 0x94 → 9600bps */
    TL1 = T1_RELOAD_9600;
#else
    TH1 = T1_RELOAD_115200;                 /* 0xF7 → 115200bps */
    TL1 = T1_RELOAD_115200;
#endif
    ES = 1;                                 /* 允许串口1中断(接收) */
    TR1 = 1;                                /* 启动T1 */
#else
    /* SCON=0x50 → S1BRT=1(选T2) → T2x12=1(T2 1T) → TH2/TL2重装 → T2R=1(启动T2)
       与 AI8051U 手册19.4.4"串口1默认用定时器2做波特率发生器"一致 */
    AUXR |= S1BRT;                          /* 波特率源 = T2 */
    AUXR |= T2x12;                          /* T2 1T模式 */
#if UART1_BAUD_9600
    TH2 = (uint8_t)(T2_RELOAD_9600 >> 8);   /* 0xFCA0 → 9600bps (与示例逐字节一致) */
    TL2 = (uint8_t)(T2_RELOAD_9600 & 0xFF);
#else
    TH2 = (uint8_t)(T2_RELOAD_115200 >> 8); /* 0xFFB8 → 115200bps */
    TL2 = (uint8_t)(T2_RELOAD_115200 & 0xFF);
#endif
    AUXR |= T2R;                            /* 启动T2 */
    ES = 1;                                 /* 允许串口1中断(接收) */
#endif

    printf("[UART1] pin=default (P_SW1 untouched, expect P3.0/P3.1)\r\n");
#if UART1_BAUD_9600
#if UART1_BAUD_SRC_T1
    printf("[UART1] baud src=T1 9600bps reload=0x94 TR1=1\r\n");
#else
    printf("[UART1] baud src=T2 9600bps reload=0xFCA0 T2R=1\r\n");
#endif
#else
#if UART1_BAUD_SRC_T1
    printf("[UART1] baud src=T1 115200bps reload=0xF7 TR1=1\r\n");
#else
    printf("[UART1] baud src=T2 115200bps reload=0xFFB8 T2R=1\r\n");
#endif
#endif
    printf("[UART1] init OK\r\n");
}

/*  Keil C51 printf字符输出重定向: 等价STM32 HAL_UART_Transmit
   (printf("%s"/"%d"/"%x")均经由本函数从UART1 TXD(P3.7)输出, 见UartInit引脚组重映射)
 */
char putchar(char c)
{
    uint32_t timeout = PUTCHAR_TIMEOUT_LOOPS;   /* 32位计数(207360>65535),
                                                   若用16位会截断回绕, 见ai8051_bsp.h常量区 */

    SBUF = c;                               /* 启动发送 */
    while(!TI)
    {
        if(--timeout == 0UL)                /* 软件循环计数超时(不占任何定时器) */
        {
            BSP_SetUartTxError();           /* 错误标志保持至复位 */
            TI = 0;                         /* 防竞态残留, 主流程继续 */
            return c;
        }
    }
    TI = 0;                                 /* 正常路径: 清发送完成标志 */
    return c;
}

/* UART1 接收中断: 行缓存, 收到'\n'置标志 (逻辑一致) */
void Uart1_ISR(void) interrupt 4
{
    /*  data为C51保留关键字, 更名uartData */
    uint8_t uartData;

    if(RI)
    {
        RI = 0;
        uartData = SBUF;

        if(uart1_rxLen >= AT_UART_MX_RX_LEN - 1)
        {
            /* 超出缓冲区: 复位缓冲 (为打印+复位) */
            uart1_rxLen = 0;
        }

        if(uart1_flagCmdParse)              /* 上一条指令还未被处理 */
        {
            /* 忙, 丢弃当前字节 */
        }
        else
        {
            uart1_rxBuf[uart1_rxLen] = uartData;
            uart1_rxLen++;
            if(uartData == '\n')
            {
                uart1_flagCmdParse = true;  /* 通知主循环解析 */
            }
        }
    }
}


/* LED 心跳: 主循环每迭代调用一次。
   正常: 每500次(≈500ms)翻转一次(约1s完整周期慢闪);
   错误: g_uart1TxErr置位时切为每125次(≈125ms)翻转(4Hz快闪), 与正常肉眼可区分。
 */
void BSP_HeartbeatTask(void)
{
    static unsigned int data hbCnt = 0;     /* 500<65535, 16位无溢出风险 */

    hbCnt++;
    if(BSP_GetUartTxError())
    {
        if(hbCnt >= HEARTBEAT_PERIOD_MS / 4)    /* 错误: 125ms间隔快闪 */
        {
            hbCnt = 0;
            RA05_LED = !RA05_LED;             /* 单路LED翻转 */
        }
    }
    else
    {
        if(hbCnt >= HEARTBEAT_PERIOD_MS)        /* 正常: 500ms翻转一次 */
        {
            hbCnt = 0;
            RA05_LED = !RA05_LED;             /* 单路LED翻转 */
        }
    }
}


void BSP_UartPollTask(void)
{
    static uint16_t data diagCnt = 0;       /* 热点计数器放data区(同hbCnt) */

    if(uart1_flagCmdParse)
    {
        uart1_rxBuf[uart1_rxLen] = '\0';    /* 补串结束符(ISR保证rxLen≤31<buf[32], 安全) */
        printf("[UART1] RX echo: %s", uart1_rxBuf);
        uart1_rxLen = 0;
        uart1_flagCmdParse = false;
    }

    if(++diagCnt >= 1000)
    {
        diagCnt = 0;
        if(BSP_GetUartTxError())
        {
            printf("[UART1] TX TIMEOUT occurred\r\n");
        }
    }
}

/* ============================ 端口初始化 ============================ */

static void PortInit(void)
{
    P0M1 = 0x00;  P0M0 = 0x00;
    P1M1 = 0x00;  P1M0 = 0x00;
    P2M1 = 0x00;  P2M0 = 0x00;
    P3M1 = 0x00;  P3M0 = 0x00;
    P4M1 = 0x00;  P4M0 = 0x00;
    P5M1 = 0x00;  P5M0 = 0x00;
    P6M1 = 0x00;  P6M0 = 0x00;
    P7M1 = 0x00;  P7M0 = 0x00;

    P0 = 0xFF;  P1 = 0xFF;  P2 = 0xFF;  P3 = 0xFF;
    P4 = 0xFF;  P5 = 0xFF;  P6 = 0xFF;  P7 = 0xFF;

    /* Ra-05 控制脚: RESET 推挽输出并保持高(不复位) */
    P3M0 |= 0x20;                           /* P3.5 推挽 */

    /*  心跳LED(P2.0)推挽输出, 初始高电平(熄灭) */
    P2M1 &= ~0x01;
    P2M0 |=  0x01;                          /* P2.0 推挽 */
    P2  |=  0x01;                           /* 初始高(熄灭) */

    /* BUSY(P3.4)/DIO1(P1.0)/DIO2(P1.1)/DIO3(P1.2) 保持准双向口(弱上拉输入) */
}

/* ============================ 系统初始化 ============================ */

void HwInit(void)
{
    /*
     * 时钟/等待周期: 主频由STC-ISP下载时设定(33.1776MHz),
     * 程序内无需配置时钟树, 只需放开取指与XDATA访问等待:
     *   WTST=0  取程序代码零等待
     *   CKCON=0 访问片内xdata零等待
     * EAXFR=1 允许MOVX访问扩展SFR区(0xFD00~0xFEFF), 不影响0x0000~0x7DFF
     *         的XRAM变量区(Keil Large模式变量仍正常访问)
     */
    EAXSFR();                               /* P_SW2 |= 0x80 */
    WTST = 0;
    CKCON = 0;

    PortInit();
    UartInit();

    printf("[BSP] port ok\r\n");
    SpiInit();
    printf("[BSP] spi ok\r\n");

    /* 定时器0: 16位自动重载 + 1T计数, 供Delay_us/Delay_ms使用 */
    TMOD &= 0xF0;                           /* T0 方式0(16位自动重载) */
    AUXR |= T0x12;                          /* T0 1T模式 */
    printf("[BSP] t0 ok\r\n");

#if (RA05_DIO1_IRQ_EN)
    /* DIO1(P1.0) 上升沿端口中断: IM0=1/IM1=0 → 上升沿触发 */
    EAXSFR();
    P1IM0 |= 0x01;
    P1IM1 &= ~0x01;
    P1IE  |= 0x01;                          /* 使能P1.0中断 */
#endif

    EA = 1;                                 /* 开总中断 */
    printf("[BSP] EA on\r\n");              /* 自检标记 */


    {
        uint8_t i;
        for(i = 0; i < 3; i++)
        {
            RA05_LED = 0;
            Delay_ms(50);
            RA05_LED = 1;
            Delay_ms(50);
        }
    }
}

#if (RA05_DIO1_IRQ_EN)
#include "sx1281.h"                         /* SX1281OnDioIrq */
/* DIO1 端口中断服务: 借用保留中断号13入口(向量0x6B),
   由 port_int_vec.a51 在P1口中断向量0x133处放置 LJMP 0x6B 完成中转 */
void Port1_ISR(void) interrupt 13
{
    uint8_t intf;

    intf = P1INTF;
    if(intf)
    {
        P1INTF = 0x00;                      /* 写0清除中断标志 */
        if(intf & 0x01)                     /* P1.0 = DIO1 上升沿 */
        {
            /* 置标志即可, 实际中断处理由主循环ProcessIrqs完成
               (EXTI1_IRQHandler仅置gpio_test位一致) */
            SX1281OnDioIrq();               /* 见sx1281.c */
        }
    }
}
#endif
