/* ============================================================================
 * main.c  AI8051U + Ra-05(SX1281) [烧录：8bit + 33.1776Mhz]
 * ---------------------------------------------------------------------------
 * 应用逻辑:
 *   HwInit → 打印banner → Radio.Init → SetRegulatorMode(DCDC) → radio_init
 *   → 读固件版本 → SetDioIrqParams → SendPayload → 主循环轮询IRQ并分发回调
 *
 * 说明:
 *   1. 硬件初始化: HwInit()(ai8051_bsp.c)
 *   2. C51不支持(TickTime_t){...}复合字面量, 改为局部TickTime_t变量赋值
 *   3. printf重定向: 通过ai8051_bsp.c中putchar()走UART1(115200-8-N-1)
 *   4. 主循环轮询Radio.GetIrqStatus() → SX1281ProcessIrqs()
 * ---------------------------------------------------------------------------
 */

#include <string.h>
#include <stdio.h>
#include "ai8051_bsp.h"
#include "radio.h"

/* ===================== 应用配置 ===================== */
#define FACTORY_TEST_VERSION    "V1.0"

#define RF_BL_ADV_CHANNEL_38    2426000000UL

#define RF_FREQUENCY            RF_BL_ADV_CHANNEL_38    /* 2426MHz */

#define TX_OUTPUT_POWER         13                       /* dBm [-18..13] */

#define BUFFER_SIZE             20

#define TX_TIMEOUT_VALUE        10000                    /* ms */

#define RX_TIMEOUT_VALUE        1000                     /* ms */

#define RX_TIMEOUT_TICK_SIZE    RADIO_TICK_SIZE_1000_US

/* 发送模式: 1=启动即发送SendMsg, 0=进入连续接收 */
#define SEND_MODE 1

/* 应用状态机 */
typedef enum
{
    APP_LOWPOWER,
    APP_RX,
    APP_RX_TIMEOUT,
    APP_RX_ERROR,
    APP_TX,
    APP_TX_TIMEOUT,
}AppStates_t;

/* ===================== 回调函数前向声明 ===================== */
void OnTxDone( void );
void OnRxDone( void );
void OnTxTimeout( void );
void OnRxTimeout( void );
void OnRxError( IrqErrorCode_t errorCode );

/* ===================== 应用全局变量 ================= */
const uint8_t SendMsg[] = "SendTest_1";
#define SendMsgSIZE 10

int nums = 0;

uint8_t BufferSize = BUFFER_SIZE;
uint8_t Buffer[BUFFER_SIZE];

/* RX/TX IRQ掩码: 收发两个分支各自使用 */
uint16_t RxIrqMask = IRQ_RX_DONE | IRQ_RX_TX_TIMEOUT;
uint16_t TxIrqMask = IRQ_TX_DONE | IRQ_RX_TX_TIMEOUT;

AppStates_t AppState = APP_LOWPOWER;

PacketParams_t packetParams;
PacketStatus_t packetStatus;

RadioCallbacks_t Callbacks =
{
    &OnTxDone,        /* txDone       */
    &OnRxDone,        /* rxDone       */
    NULL,             /* syncWordDone */
    NULL,             /* headerDone   */
    &OnTxTimeout,     /* txTimeout    */
    &OnRxTimeout,     /* rxTimeout    */
    &OnRxError,       /* rxError      */
    NULL,             /* cadDone      */
};

/* ===================== 射频初始化 ============ */
void radio_init( void )
{
    ModulationParams_t modulationParams;
    modulationParams.PacketType = PACKET_TYPE_LORA;
    modulationParams.Params.LoRa.SpreadingFactor = LORA_SF10;
    modulationParams.Params.LoRa.Bandwidth = LORA_BW_1600;
    modulationParams.Params.LoRa.CodingRate = LORA_CR_4_7;

    packetParams.PacketType = PACKET_TYPE_LORA;
    packetParams.Params.LoRa.PreambleLength = 20;
    packetParams.Params.LoRa.HeaderType = LORA_PACKET_VARIABLE_LENGTH;
    packetParams.Params.LoRa.PayloadLength = BUFFER_SIZE;
    packetParams.Params.LoRa.CrcMode = LORA_CRC_ON;
    packetParams.Params.LoRa.InvertIQ = LORA_IQ_NORMAL;

    Radio.SetStandby( STDBY_XOSC );                 /* 设置待机模式 */
    Radio.WriteRegister( 0x093C, 0x1 );             /* 频偏补偿模式, 手册要求固定写1 */

    switch( modulationParams.Params.LoRa.SpreadingFactor )
    {
        case LORA_SF5:
        case LORA_SF6:
            Radio.WriteRegister( 0x0925, 0x1E );
            break;
        case LORA_SF7:
        case LORA_SF8:
            Radio.WriteRegister( 0x0925, 0x37 );
            break;
        case LORA_SF9:
        case LORA_SF10:
        case LORA_SF11:
        case LORA_SF12:
            Radio.WriteRegister( 0x0925, 0x32 );
            break;
    }

    Radio.SetPacketType( modulationParams.PacketType );     /* 设置封装类型 */
    Radio.SetModulationParams( &modulationParams );         /* 设置调制参数 */
    Radio.SetPacketParams( &packetParams );                 /* 设置数据包参数 */
    Radio.SetRfFrequency( RF_FREQUENCY );                   /* 设置射频频率 */
    Radio.SetBufferBaseAddresses( 0x00, 0x00 );             /* 设置收发缓冲基址 */
    Radio.SetTxParams( TX_OUTPUT_POWER, RADIO_RAMP_02_US ); /* 设置发射功率 */
}

/* ===================== 主函数 ========================================= */
void main( void )
{
    /* C51不支持复合字面量, Tx超时改为局部变量构造 */
    TickTime_t txTimeout;

    HwInit( );                                              /* Ai8051外设初始化 */

    printf( "\r\n" );
    printf( "/***********************************************\r\n" );
    printf( "************************************************\r\n" );
    printf( "*             SX1281 LoRa_PingPong            *\r\n" );
    printf( "* version:%-37s*\r\n", FACTORY_TEST_VERSION );
    printf( "* compile time:%13s-%-18s*\r\n", __DATE__, __TIME__ );
    printf( "************************************************\r\n" );
    printf( "************************************************/\r\n" );

    Radio.Init( &Callbacks );
    Radio.SetRegulatorMode( USE_DCDC );                     /* DCDC稳压模式 */
    memset( &Buffer, 0x00, BufferSize );
    radio_init( );
    printf( "The version: 0x%x\r\n", Radio.GetFirmwareVersion( ) );

#if (0 == SEND_MODE)
    SX1281SetDioIrqParams( RxIrqMask, IRQ_RADIO_NONE, IRQ_RADIO_NONE, IRQ_RADIO_NONE );
#else
    SX1281SetDioIrqParams( TxIrqMask, IRQ_RADIO_NONE, IRQ_RADIO_NONE, IRQ_RADIO_NONE );
#endif

    txTimeout.Step    = RX_TIMEOUT_TICK_SIZE;
    txTimeout.NbSteps = TX_TIMEOUT_VALUE;

#if (0 == SEND_MODE)
    /* 接收模式: 1000us tick * 0xFFFF 进入RX(单段最长≈65.5s, 靠回调重进RX续接);
       SetRx含结构体参数, 直接调用SX1281SetRx(C212) */
    {
        TickTime_t rxTimeout;
        rxTimeout.Step    = RX_TIMEOUT_TICK_SIZE;
        rxTimeout.NbSteps = 0xFFFF;
        SX1281SetRx( rxTimeout );
    }
#elif (1 == SEND_MODE)
    /* 发送模式: 发送SendMsg后由OnTxDone回调继续重发;
       SendPayload含结构体参数, 直接调用SX1281SendPayload(C212) */
    memcpy( Buffer, SendMsg, SendMsgSIZE );
    SX1281SendPayload( Buffer, BufferSize, txTimeout );
#endif

    while( 1 )
    {
        BSP_HeartbeatTask( );
        BSP_UartPollTask( );

        while( !Radio.GetIrqStatus( ) )
        {
            Delay_ms( 1 );
            BSP_HeartbeatTask( );           /* 无事件路径: 1ms节拍心跳/回显/诊断 */
            BSP_UartPollTask( );
        }
        SX1281ProcessIrqs( );
    }
}

/* ===================== 射频事件回调 =================== */
void OnTxDone( void )
{
    AppState = APP_TX;
    printf( "<>>>>>>>>OnTxDone\r\n" );

#if (1 == SEND_MODE)
    {
        TickTime_t txTimeout;
        txTimeout.Step    = RX_TIMEOUT_TICK_SIZE;
        txTimeout.NbSteps = TX_TIMEOUT_VALUE;
        memcpy( Buffer, SendMsg, SendMsgSIZE );
        SX1281SendPayload( Buffer, BufferSize, txTimeout );
    }
#endif
}

void OnRxDone( void )
{
    /* C90: 局部变量声明置函数开头 */
    uint8_t rxSize = 0;
    uint8_t i;

    AppState = APP_RX;
    nums++;
    printf( "<>>>>>>>>OnRxDone,Order number: %d\r\n", nums );

    /* 读取实际收到的数据 */
    memset( Buffer, 0x00, BUFFER_SIZE );
    if( SX1281GetPayload( Buffer, &rxSize, BUFFER_SIZE ) == 0 )
    {

        if( rxSize > BUFFER_SIZE )
        {
            rxSize = BUFFER_SIZE;
        }
        printf( "  RX size: %u, data: ", (unsigned int)rxSize );
        for( i = 0; i < rxSize; i++ )
        {
            printf( "%c", Buffer[i] );
        }
        printf( "\r\n" );
    }
    else
    {
        printf( "  RX payload too long\r\n" );
    }


    {
        TickTime_t rxTimeout;
        rxTimeout.Step    = RX_TIMEOUT_TICK_SIZE;
        rxTimeout.NbSteps = 0xFFFF;
        SX1281SetRx( rxTimeout );
    }
}

void OnTxTimeout( void )
{
    TickTime_t txTimeout;

    AppState = APP_TX_TIMEOUT;
    printf( "<>>>>>>>>TX_TIMEOUT\n\r" );

    txTimeout.Step    = RX_TIMEOUT_TICK_SIZE;
    txTimeout.NbSteps = TX_TIMEOUT_VALUE;
    SX1281SendPayload( (uint8_t *)"12345", 10, txTimeout );
}

void OnRxTimeout( void )
{
    AppState = APP_RX_TIMEOUT;
    printf( "<>>>>>>>>OnRxTimeout\r\n" );


    {
        TickTime_t rxTimeout;
        rxTimeout.Step    = RX_TIMEOUT_TICK_SIZE;
        rxTimeout.NbSteps = 0xFFFF;
        SX1281SetRx( rxTimeout );
    }
}

void OnRxError( IrqErrorCode_t errorCode )
{
    errorCode = errorCode;                 
    AppState = APP_RX_ERROR;
    printf( "RXE<>>>>>>>>\n\r" );
}
