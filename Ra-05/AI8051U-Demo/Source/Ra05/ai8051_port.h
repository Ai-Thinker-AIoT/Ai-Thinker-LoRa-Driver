/*
 * ai8051_port.h
 * ---------------------------------------------------------------------------
 *  AI8051U (STC8051U-8Bit 内核, Keil C51) 平台类型适配
 * : STM32F103 + SX1281 (sx1281_driver_1.0)
 * 说明  : Keil C51 无 <stdint.h>/<stdbool.h>, 此处提供等价类型定义;
 *         C51 中 int=16bit, long=32bit, double==float(32bit IEEE754)。
 * ---------------------------------------------------------------------------
 */
#ifndef __AI8051_PORT_H__
#define __AI8051_PORT_H__

#include <stdio.h>      /* printf / sscanf 原型 */
#include <string.h>     /* memcpy / memset / strlen */

/* ---- 定宽类型 (Keil C51 经典定义) ---- */
typedef unsigned char   uint8_t;
typedef unsigned int    uint16_t;
typedef unsigned long   uint32_t;
typedef signed char     int8_t;
typedef signed int      int16_t;
typedef signed long     int32_t;

/* ---- 布尔类型 (C51 无 stdbool.h) ---- */
typedef unsigned char   bool;
#ifndef true
#define true            1
#endif
#ifndef false
#define false           0
#endif

#ifndef NULL
#define NULL            ((void *)0)
#endif

/* ---- 开/关总中断 (替代 Cortex-M 的 __disable_irq/__enable_irq) ---- */
#define PORT_DISABLE_IRQ()      (EA = 0)
#define PORT_ENABLE_IRQ()       (EA = 1)

/* ---- 主频与延时基准: 33.1776MHz (STC-ISP 下载时设定, 与模板一致) ---- */
#define AI8051_SYS_CLK_HZ       33177600UL

#endif /* __AI8051_PORT_H__ */
