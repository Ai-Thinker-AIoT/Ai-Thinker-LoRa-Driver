/*
 * Project: Ra-01SH_Master_OLED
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
    oled_show_text_center(1, "Master", 16);
    oled_instance_select(0);
    {
        static char fmt_buf[128];
        snprintf(fmt_buf, sizeof(fmt_buf), "ACK: %d", ack_num);
        oled_show_text_center(2, fmt_buf, 16);
    }
    oled_instance_select(0);
    {
        static char fmt_buf[128];
        snprintf(fmt_buf, sizeof(fmt_buf), "REP: %d", rep_num);
        oled_show_text_center(3, fmt_buf, 16);
    }
    bsp_spi_init("SPI1", "PA5", "PA7", "PA6", "PA4");
    bsp_gpio_init("PA4", BSP_GPIO_OUT_PP);
    bsp_gpio_write("PA4", 1);
    TileMCU_Ra_01SH_Init("SPI1", "PA4", "PB1", "PB14", "PA0");
    TileMCU_Ra_01SH_LoraConfig(868.0f, 125, 9, 1, 22, 0x12, 1, 8); /* CR=4/5 */
    bsp_uart_send("USART1", "=== TileMCU Ra-01SH PingPong-OLED [Master-OLED] | SX1262 | 868.0 MHz BW125 SF9 CR4/5 22dBm ===\r\n");
    TileMCU_Ra_01SH_LoraStartReceive(1000);
    while (1) {
        {
            uint8_t rx_buf[64];
            rx_len = TileMCU_Ra_01SH_Receive(rx_buf, (int)sizeof(rx_buf));
            if (rx_len < 0) rx_len = 0;
            if (rx_len > (int)sizeof(rx_buf)) rx_len = (int)sizeof(rx_buf);
            memcpy(lora_rx_msg, rx_buf, (size_t)rx_len);
            lora_rx_msg[rx_len] = '\0';
        }
        if (rx_len > 0) {
            TileMCU_Ra_01SH_LoRaReadSignal(&rssi, &snr);
            if (sscanf(lora_rx_msg, "M:%d", &ack_num) == 1) {
                rx_count += 1;
                rep_num += 1;
                oled_instance_select(0);
                {
                    static char fmt_buf[128];
                    snprintf(fmt_buf, sizeof(fmt_buf), "ACK: %d", ack_num);
                    oled_show_text_center(2, fmt_buf, 16);
                }
                oled_instance_select(0);
                {
                    static char fmt_buf[128];
                    snprintf(fmt_buf, sizeof(fmt_buf), "REP: %d", rep_num);
                    oled_show_text_center(3, fmt_buf, 16);
                }
                if (is_master) {
                    is_master = false;
                } else {
                    /* 空分支 */
                }
                {
                    char fmt_buf[192];
                    snprintf(fmt_buf, sizeof(fmt_buf), "RX M:%d -> ACK:%d REP:%d\r\n", ack_num, ack_num, rep_num);
                    bsp_uart_send("USART1", fmt_buf);
                }
                bsp_delay_ms(10U);
                { static char tx_pkt[32]; snprintf(tx_pkt, sizeof(tx_pkt), "S:%d", rep_num); TileMCU_Ra_01SH_SendText(tx_pkt); }
                {
                    char fmt_buf[192];
                    snprintf(fmt_buf, sizeof(fmt_buf), "TX S:%d OK\r\n", rep_num);
                    bsp_uart_send("USART1", fmt_buf);
                }
                TileMCU_Ra_01SH_LoraStartReceive(1000);
            } else {
                if (sscanf(lora_rx_msg, "S:%d", &ack_num) == 1) {
                    rx_count += 1;
                    rep_num += 1;
                    oled_instance_select(0);
                    {
                        static char fmt_buf[128];
                        snprintf(fmt_buf, sizeof(fmt_buf), "ACK: %d", ack_num);
                        oled_show_text_center(2, fmt_buf, 16);
                    }
                    oled_instance_select(0);
                    {
                        static char fmt_buf[128];
                        snprintf(fmt_buf, sizeof(fmt_buf), "REP: %d", rep_num);
                        oled_show_text_center(3, fmt_buf, 16);
                    }
                    {
                        char fmt_buf[192];
                        snprintf(fmt_buf, sizeof(fmt_buf), "RX S:%d -> ACK:%d REP:%d\r\n", ack_num, ack_num, rep_num);
                        bsp_uart_send("USART1", fmt_buf);
                    }
                    if (is_master) {
                        bsp_delay_ms(1000U);
                        { static char tx_pkt[32]; snprintf(tx_pkt, sizeof(tx_pkt), "M:%d", rep_num); TileMCU_Ra_01SH_SendText(tx_pkt); }
                        tx_count += 1;
                        {
                            char fmt_buf[192];
                            snprintf(fmt_buf, sizeof(fmt_buf), "TX M:%d OK\r\n", rep_num);
                            bsp_uart_send("USART1", fmt_buf);
                        }
                        TileMCU_Ra_01SH_LoraStartReceive(1000);
                    } else {
                        TileMCU_Ra_01SH_LoraStartReceive(1000);
                    }
                } else {
                    bsp_uart_send("USART1", "RX unknown packet, ignored\r\n");
                    TileMCU_Ra_01SH_LoraStartReceive(1000);
                }
            }
        } else {
            if (is_master) {
                bsp_delay_ms(1000U);
                rep_num += 1;
                oled_instance_select(0);
                {
                    static char fmt_buf[128];
                    snprintf(fmt_buf, sizeof(fmt_buf), "ACK: %d", ack_num);
                    oled_show_text_center(2, fmt_buf, 16);
                }
                oled_instance_select(0);
                {
                    static char fmt_buf[128];
                    snprintf(fmt_buf, sizeof(fmt_buf), "REP: %d", rep_num);
                    oled_show_text_center(3, fmt_buf, 16);
                }
                { static char tx_pkt[32]; snprintf(tx_pkt, sizeof(tx_pkt), "M:%d", rep_num); TileMCU_Ra_01SH_SendText(tx_pkt); }
                tx_count += 1;
                {
                    char fmt_buf[192];
                    snprintf(fmt_buf, sizeof(fmt_buf), "RX timeout -> TX M:%d (ACK:%d REP:%d)\r\n", rep_num, ack_num, rep_num);
                    bsp_uart_send("USART1", fmt_buf);
                }
                TileMCU_Ra_01SH_LoraStartReceive(1000);
            } else {
                TileMCU_Ra_01SH_LoraStartReceive(1000);
            }
        }
    }
    return 0;
}
