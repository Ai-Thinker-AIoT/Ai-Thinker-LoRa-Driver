/*
  ______                              _
 / _____)             _              | |
( (____  _____ ____ _| |_ _____  ____| |__
 \____ \| ___ |    (_   _) ___ |/ ___)  _ \
 _____) ) ____| | | || |_| ____( (___| | | |
(______/|_____)_|_|_| \__)_____)\____)_| |_|
    (C)2016 Semtech

Description: Handling of the node configuration protocol

License: Revised BSD License, see LICENSE.TXT file include in the project

Maintainer: Miguel Luis, Gregory Cristian and Matthieu Verdy

===============================================================================
 AI8051U 版本
- 依赖 STM32 HAL(GPIO/SPI/Delay/__disable_irq), 本文件全部替换为
  ai8051_bsp 提供的接口: RA05_NSS/RA05_BUSY sbit、SpiIn/SpiInOut、Delay_ms
- halTxBuffer/halRxBuffer 由 0xFFF 缩减为 260 字节:
  SX1281 最大单次SPI事务 = 读Payload(255+3=258) / hex解析写寄存器(3+256=259),
  260 字节覆盖全部协议事务, 节省约 7.8KB XRAM
- SX1281HalClearInstructionRam 改为逐字节流式发送(无需4KB大缓冲)
- __disable_irq/__enable_irq → EA=0/EA=1
===============================================================================
*/
#include <string.h>
#include "sx1281-hal.h"
#include "radio.h"      /*  struct Radio_s定义在此, 同样包含 */

/*!
 * \brief Define the size of tx and rx hal buffers
 *
 * The Tx and Rx hal buffers are used for SPI communication to
 * store data to be sent/receive to/from the chip.
 *
 */
#define MAX_HAL_BUFFER_SIZE   260

/*!
 * Radio driver structure initialization
 */
const struct Radio_s Radio =
{
    SX1281Init,
    SX1281HalReset,
    SX1281GetStatus,
    SX1281HalWriteCommand,
    SX1281HalReadCommand,
    SX1281HalWriteRegisters,
    SX1281HalWriteRegister,
    SX1281HalReadRegisters,
    SX1281HalReadRegister,
    SX1281HalWriteBuffer,
    SX1281HalReadBuffer,
    SX1281HalGetDioStatus,
    SX1281GetFirmwareVersion,
    SX1281SetRegulatorMode,
    SX1281SetStandby,
    SX1281SetPacketType,
    SX1281SetModulationParams,
    SX1281SetPacketParams,
    SX1281SetRfFrequency,
    SX1281SetBufferBaseAddresses,
    SX1281SetTxParams,
    SX1281SetDioIrqParams,
    SX1281SetSyncWord,
    SX1281SetRx,
    SX1281GetPayload,
    SX1281SendPayload,
    SX1281SetPollingMode,
    SX1281SetInterruptMode,
    SX1281SetRegistersDefault,
    SX1281GetOpMode,
    SX1281SetSleep,
    SX1281SetFs,
    SX1281SetTx,
    SX1281SetRxDutyCycle,
    SX1281SetCad,
    SX1281SetTxContinuousWave,
    SX1281SetTxContinuousPreamble,
    SX1281GetPacketType,
    SX1281SetCadParams,
    SX1281GetRxBufferStatus,
    SX1281GetPacketStatus,
    SX1281GetRssiInst,
    SX1281GetIrqStatus,
    SX1281ClearIrqStatus,
    SX1281Calibrate,
    SX1281SetSaveContext,
    SX1281SetAutoTx,
    SX1281SetAutoFS,
    SX1281SetLongPreamble,
    SX1281SetPayload,
    SX1281SetSyncWordErrorTolerance,
    SX1281SetCrcSeed,
    SX1281SetBleAccessAddress,
    SX1281SetBleAdvertizerAccessAddress,
    SX1281SetCrcPolynomial,
    SX1281SetWhiteningSeed,
    SX1281GetFrequencyError,
};

static uint8_t halTxBuffer[MAX_HAL_BUFFER_SIZE] = {0x00};
static uint8_t halRxBuffer[MAX_HAL_BUFFER_SIZE] = {0x00};

/*!
 * \brief Used to block execution waiting for low state on radio busy pin.
 *        Essentially used in SPI communications
 */
void SX1281HalWaitOnBusy( void )
{
    while( RA05_BUSY );
}

void SX1281HalInit( DioIrqHandler **irqHandlers )
{
    irqHandlers = irqHandlers;            
    SX1281HalReset( );
    //SX1281HalIoIrqInit( irqHandlers );
}

void SX1281HalIoIrqInit( DioIrqHandler **irqHandlers )
{
    /*  注册EXTI回调; Ai8051上DIO1中断固定连接SX1281OnDioIrq,
       由 ai8051_bsp.c 中 Port1_ISR (RA05_DIO1_IRQ_EN=1时) 直接调用 */
    irqHandlers = irqHandlers;             
}

void SX1281HalReset( void )
{
    /*  GpioWrite(STM32) → sbit 直接赋值 */
    GPIO_WRITE( RA05_RESET, 1 );
    Delay_ms( 20 );
    GPIO_WRITE( RA05_RESET, 0 );
    Delay_ms( 50 );
    GPIO_WRITE( RA05_RESET, 1 );
    Delay_ms( 20 );
}

void SX1281HalClearInstructionRam( void )
{
    // Clearing the instruction RAM is writing 0x00s on every bytes of the
    // instruction RAM
    uint16_t index;
    uint8_t txHeader[3];
    uint8_t zero = 0x00;

    txHeader[0] = RADIO_WRITE_REGISTER;
    txHeader[1] = ( IRAM_START_ADDRESS >> 8 ) & 0x00FF;
    txHeader[2] = IRAM_START_ADDRESS & 0x00FF;

    SX1281HalWaitOnBusy( );

    RA05_NSS = 0;

    SpiIn( txHeader, 3 );
    for( index = 0; index < IRAM_SIZE; index++ )
    {
        SpiIn( &zero, 1 );
    }

    RA05_NSS = 1;

    SX1281HalWaitOnBusy( );
}

void SX1281HalWakeup( void )
{
    PORT_DISABLE_IRQ( );

    RA05_NSS = 0;

    halTxBuffer[0] = RADIO_GET_STATUS;
    halTxBuffer[1] = 0x00;
    SpiIn( halTxBuffer, 2 );

    RA05_NSS = 1;

    // Wait for chip to be ready.
    SX1281HalWaitOnBusy( );

    PORT_ENABLE_IRQ( );
}

void SX1281HalWriteCommand( RadioCommands_t command, uint8_t *buffer, uint16_t size )
{
    uint16_t halSize  = size + 1;
    SX1281HalWaitOnBusy( );

    RA05_NSS = 0;

    halTxBuffer[0] = command;
    if( size != 0 )
    {
        memcpy( halTxBuffer + 1, ( uint8_t * )buffer, size );
    }

    SpiIn( halTxBuffer, halSize );

    RA05_NSS = 1;

    if( command != RADIO_SET_SLEEP )
    {
        SX1281HalWaitOnBusy( );
    }
}

void SX1281HalReadCommand( RadioCommands_t command, uint8_t *buffer, uint16_t size )
{
    uint16_t halSize = 2 + size;
    uint16_t index;
    halTxBuffer[0] = command;
    halTxBuffer[1] = 0x00;
    for( index = 0; index < size; index++ )
    {
        halTxBuffer[2+index] = 0x00;
    }

    SX1281HalWaitOnBusy( );

    RA05_NSS = 0;

    SpiInOut( halTxBuffer, halRxBuffer, halSize );

    memcpy( buffer, halRxBuffer + 2, size );

    RA05_NSS = 1;

    SX1281HalWaitOnBusy( );
}

void SX1281HalWriteRegisters( uint16_t address, uint8_t *buffer, uint16_t size )
{
    uint16_t halSize = size + 3;
    halTxBuffer[0] = RADIO_WRITE_REGISTER;
    halTxBuffer[1] = ( address & 0xFF00 ) >> 8;
    halTxBuffer[2] = address & 0x00FF;
    memcpy( halTxBuffer + 3, buffer, size );

    SX1281HalWaitOnBusy( );

    RA05_NSS = 0;

    SpiIn( halTxBuffer, halSize );

    RA05_NSS = 1;

    SX1281HalWaitOnBusy( );
}

void SX1281HalWriteRegister( uint16_t address, uint8_t value )
{
    SX1281HalWriteRegisters( address, &value, 1 );
}

void SX1281HalReadRegisters( uint16_t address, uint8_t *buffer, uint16_t size )
{
    uint16_t halSize = 4 + size;
    uint16_t index;
    halTxBuffer[0] = RADIO_READ_REGISTER;
    halTxBuffer[1] = ( address & 0xFF00 ) >> 8;
    halTxBuffer[2] = address & 0x00FF;
    halTxBuffer[3] = 0x00;
    for( index = 0; index < size; index++ )
    {
        halTxBuffer[4+index] = 0x00;
    }

    SX1281HalWaitOnBusy( );

    RA05_NSS = 0;

    SpiInOut( halTxBuffer, halRxBuffer, halSize );

    memcpy( buffer, halRxBuffer + 4, size );

    RA05_NSS = 1;

    SX1281HalWaitOnBusy( );
}

uint8_t SX1281HalReadRegister( uint16_t address )
{
    /*  data为C51保留关键字, 更名regData */
    uint8_t regData;

    SX1281HalReadRegisters( address, &regData, 1 );

    return regData;
}

void SX1281HalWriteBuffer( uint8_t offset, uint8_t *buffer, uint8_t size )
{
    uint16_t halSize = size + 2;
    halTxBuffer[0] = RADIO_WRITE_BUFFER;
    halTxBuffer[1] = ( offset ) >> 8;
    memcpy( halTxBuffer + 2, buffer, size );

    SX1281HalWaitOnBusy( );

    RA05_NSS = 0;

    SpiIn( halTxBuffer, halSize );

    RA05_NSS = 1;

    SX1281HalWaitOnBusy( );
}

void SX1281HalReadBuffer( uint8_t offset, uint8_t *buffer, uint8_t size )
{
    uint16_t halSize = size + 3;
    uint16_t index;
    halTxBuffer[0] = RADIO_READ_BUFFER;
    halTxBuffer[1] = offset;
    halTxBuffer[2] = 0x00;
    for( index = 0; index < size; index++ )
    {
        halTxBuffer[3+index] = 0x00;
    }

    SX1281HalWaitOnBusy( );

    RA05_NSS = 0;

    SpiInOut( halTxBuffer, halRxBuffer, halSize );

    memcpy( buffer, halRxBuffer + 3, size );

    RA05_NSS = 1;

    SX1281HalWaitOnBusy( );
}

uint8_t SX1281HalGetDioStatus( void )
{
    /*  返回格式不变: bit1=DIO1, bit0=BUSY */
    return ( GPIO_READ( RA05_DIO1 ) << 1 ) | ( GPIO_READ( RA05_BUSY ) << 0 );
}
