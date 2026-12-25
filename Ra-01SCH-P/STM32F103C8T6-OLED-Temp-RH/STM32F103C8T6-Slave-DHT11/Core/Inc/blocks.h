#ifndef BSP_BLOCKS_H
#define BSP_BLOCKS_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include "bsp_hal.h"
#include "bsp_app_config.h"
#include "ra_01sch_driver.h"
#include "ra_01sch_p_driver.h"

/* 流程变量 */
extern bool is_master;
extern int rx_len;
extern int rssi;
extern int snr;
extern int tx_count;
extern int rx_count;
extern int temp;
extern int humi;

/* 数组变量 */
/* （无） */

/* 文本缓冲区 */
extern char lora_rx_msg[256];

/* 子程序 */
/* （无） */

/* 自定义 / 导入函数 */
/* （无） */

/* 中断服务函数 */
/* （无） */

#endif /* BSP_BLOCKS_H */
