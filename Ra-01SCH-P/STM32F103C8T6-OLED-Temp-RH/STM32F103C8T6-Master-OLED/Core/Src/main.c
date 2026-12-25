/*
 * Project: Ra-01SCH-P_Master_OLED
 * Chip:    STM32F103C8T6
 */
#include "bsp_hal.h"
extern void SystemClock_Config(void);
#include "stm32f1xx_hal.h"
#include "board_pins.h"
#include "bsp_app_config.h"
#include "blocks.h"
#include "oled.h"

/* ===== 用户业务代码（文件作用域，可在软件「业务代码」页编辑） ===== */
/* 在这里编写文件作用域的业务代码（全局变量、辅助函数等）。 */
/* ===== 用户业务代码结束 ===== */

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    bsp_platform_init();
    bsp_uart_init("USART1", 115200, "PA9", "PA10");
    oled_instance_select(0);
    oled_set_pins("PB10", "PB11", "", "", "", "");
    oled_init("I2C", "I2C1", "0x3C", 128, 64, "SSD1306");
    /* 字库配置块：字库/自定义字模内容在生成阶段写入 oled_font.c，无运行时操作 */
    oled_instance_select(0);
    oled_show_text_center(1, "Temp & RH", 16);
    oled_instance_select(0);
    {
        static char fmt_buf[128];
        snprintf(fmt_buf, sizeof(fmt_buf), "Temp: %d C", temp);
        oled_show_text_center(2, fmt_buf, 16);
    }
    oled_instance_select(0);
    {
        static char fmt_buf[128];
        snprintf(fmt_buf, sizeof(fmt_buf), "RH: %d %%", humi);
        oled_show_text_center(3, fmt_buf, 16);
    }
    bsp_spi_init("SPI1", "PA5", "PA7", "PA6", "PA4");
    bsp_gpio_init("PA4", BSP_GPIO_OUT_PP);
    bsp_gpio_write("PA4", 1);
    TileMCU_Ra_01SCH_P_Init("SPI1", "PA4", "PB1", "PB14", "PA0");
    TileMCU_Ra_01SCH_P_LoraConfig(868.0f, 125, 9, 1, 3, 0x12, 1, 8); /* CR=4/5 */
    bsp_uart_send("USART1", "=== TileMCU Ra-01SCH-P OLED-Temp-RH [Master-OLED] | LLCC68 | 868.0 MHz BW125 SF9 CR4/5 3dBm ===\r\n");
    TileMCU_Ra_01SCH_P_LoraStartReceive(1000);
    while (1) {
        {
            uint8_t rx_buf[64];
            rx_len = TileMCU_Ra_01SCH_P_Receive(rx_buf, (int)sizeof(rx_buf));
            if (rx_len < 0) rx_len = 0;
            if (rx_len > (int)sizeof(rx_buf)) rx_len = (int)sizeof(rx_buf);
            memcpy(lora_rx_msg, rx_buf, (size_t)rx_len);
            lora_rx_msg[rx_len] = '\0';
        }
        if (rx_len > 0) {
            TileMCU_Ra_01SCH_P_LoRaReadSignal(&rssi, &snr);
            if (strcmp(lora_rx_msg, "PING") == 0) {
                rx_count += 1;
                if (is_master) {
                    is_master = false;
                } else {
                    /* 空分支 */
                }
                bsp_uart_send("USART1", "RX PING -> reply PONG\r\n");
                bsp_delay_ms(10U);
                TileMCU_Ra_01SCH_P_SendText("PONG");
                bsp_uart_send("USART1", "TX PONG OK\r\n");
                TileMCU_Ra_01SCH_P_LoraStartReceive(1000);
            } else {
                if (strcmp(lora_rx_msg, "PONG") == 0 || sscanf(lora_rx_msg, "T:%d,H:%d", &temp, &humi) == 2) {
                    rx_count += 1;
                    {
                        char fmt_buf[192];
                        snprintf(fmt_buf, sizeof(fmt_buf), "RX Temp: %d C, RH: %d %%\\r\\n", temp, humi);
                        bsp_uart_send("USART1", fmt_buf);
                    }
                    oled_instance_select(0);
                    {
                        static char fmt_buf[128];
                        snprintf(fmt_buf, sizeof(fmt_buf), "Temp: %d C", temp);
                        oled_show_text_center(2, fmt_buf, 16);
                    }
                    oled_instance_select(0);
                    {
                        static char fmt_buf[128];
                        snprintf(fmt_buf, sizeof(fmt_buf), "RH: %d %%", humi);
                        oled_show_text_center(3, fmt_buf, 16);
                    }
                    if (is_master) {
                        bsp_delay_ms(1000U);
                        TileMCU_Ra_01SCH_P_SendText("PING");
                        tx_count += 1;
                        bsp_uart_send("USART1", "TX PING OK\r\n");
                        TileMCU_Ra_01SCH_P_LoraStartReceive(1000);
                    } else {
                        TileMCU_Ra_01SCH_P_LoraStartReceive(1000);
                    }
                } else {
                    bsp_uart_send("USART1", "RX unknown packet, ignored\r\n");
                    TileMCU_Ra_01SCH_P_LoraStartReceive(1000);
                }
            }
        } else {
            if (is_master) {
                bsp_delay_ms(1000U);
                TileMCU_Ra_01SCH_P_SendText("PING");
                tx_count += 1;
                bsp_uart_send("USART1", "RX timeout -> TX PING\r\n");
                TileMCU_Ra_01SCH_P_LoraStartReceive(1000);
            } else {
                TileMCU_Ra_01SCH_P_LoraStartReceive(1000);
            }
        }
    }
    return 0;
}
