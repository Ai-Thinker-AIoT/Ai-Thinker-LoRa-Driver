/* bsp_hal.h - STM32 HAL 板级支持层接口 */
#ifndef BSP_HAL_H
#define BSP_HAL_H

#include <stdint.h>
#include <stddef.h>

#define BSP_GPIO_OUT_PP      "BSP_GPIO_OUT_PP"
#define BSP_GPIO_OUT_OD      "BSP_GPIO_OUT_OD"
#define BSP_GPIO_IN_PULLUP   "BSP_GPIO_IN_PULLUP"
#define BSP_GPIO_IN_PULLDOWN "BSP_GPIO_IN_PULLDOWN"
#define BSP_GPIO_IN_FLOATING "BSP_GPIO_IN_FLOATING"
#define BSP_GPIO_ANALOG      "BSP_GPIO_ANALOG"

#define BSP_EDGE_RISING  "BSP_EDGE_RISING"
#define BSP_EDGE_FALLING "BSP_EDGE_FALLING"
#define BSP_EDGE_BOTH    "BSP_EDGE_BOTH"

void bsp_platform_init(void);
void bsp_trace(const char *msg);
void bsp_delay_ms(unsigned ms);
unsigned bsp_millis(void);

void bsp_gpio_init(const char *pin, const char *mode);
void bsp_gpio_write(const char *pin, int level);
void bsp_gpio_toggle(const char *pin);
int  bsp_gpio_read(const char *pin);
void bsp_exti_attach(const char *pin, const char *edge, void (*handler)(void));
void bsp_car_init(const char *pwm1, const char *pwm2, const char *pwm3, const char *pwm4, const char *in1_1, const char *in2_1, const char *in1_2, const char *in2_2, const char *in1_3, const char *in2_3, const char *in1_4, const char *in2_4, const char *en, int hz);
void bsp_car_set_motor(int motor, int speed);
void bsp_car_move(int action, int speed);
void bsp_car_flash_led(const char *pin, int times, int ms);
void bsp_car_avoidance(int distance_cm, int threshold, int forward_speed, int backward_speed, const char *led_pin);

int  bsp_adc_read(const char *instance, int channel);
void bsp_pwm_output(const char *timer, const char *channel, const char *pin, int hz, int duty);

void bsp_uart_init(const char *instance, int baud, const char *tx, const char *rx);
void bsp_uart_send(const char *instance, const char *text);
void bsp_uart_send_bytes(const char *instance, const uint8_t *data, int len);
int  bsp_uart_recv(const char *instance, uint8_t *buf, int max_len);

void bsp_i2c_init(const char *instance, int speed, const char *scl, const char *sda);
/* mode: 0 = auto, 1 = force hardware I2C, 2 = force software I2C */
void bsp_i2c_set_mode(const char *instance, int mode);
void bsp_i2c_write_reg(const char *instance, int addr, int reg, int value);
void bsp_i2c_write_bytes(const char *instance, int addr, int control, const unsigned char *data, int len);
int  bsp_i2c_read_reg(const char *instance, int addr, int reg);

void bsp_spi_init(const char *instance, const char *sck, const char *mosi, const char *miso, const char *cs);
uint8_t bsp_spi_transfer(const char *instance, uint8_t value);

/* 工程配置与 DMA 平台接口 */
void bsp_clock_config(const char *source, int sysclk_hz);
void bsp_pinmux_config(const char *pin, const char *af);
void bsp_nvic_set_priority(const char *irq, int preempt, int sub);
void bsp_dma_init(const char *instance, const char *channel, const char *direction, int length);

/* 中断回调、串口接收中断、AT 指令与通用元器件平台接口 */
typedef void (*bsp_event_cb_t)(void);
typedef void (*bsp_uart_rx_cb_t)(const uint8_t *data, int len);

void bsp_uart_set_rx_callback(const char *instance, bsp_uart_rx_cb_t handler);
void bsp_at_on_urc(const char *instance, const char *keyword, bsp_uart_rx_cb_t handler);
int  bsp_at_command(const char *instance, const char *cmd, const char *expect, int timeout_ms, char *resp, int resp_len);
int  bsp_at_wifi_join(const char *instance, const char *ssid, const char *password, int timeout_ms);
int  bsp_at_tcp_connect(const char *instance, const char *host, int port, int timeout_ms);
int  bsp_at_tcp_send(const char *instance, const char *data);
int  bsp_at_mqtt_publish(const char *instance, const char *topic, const char *payload, int qos, int timeout_ms);

void bsp_component_init(int driver_id, const char *pin, const char *bus, const char *address);
int  bsp_component_read(int driver_id, const char *channel);
void bsp_component_write(int driver_id, const char *channel, const char *value);
void bsp_component_on_event(int driver_id, int event, bsp_event_cb_t handler);

/* 具体型号器件接口（按型号专属积木生成） */
void bsp_component_select(int slot);
void bsp_component_init_model(int driver_id, const char *model, const char *pin, const char *bus, const char *address);
int  bsp_component_read_model(int driver_id, const char *model, const char *channel);
void bsp_component_write_model(int driver_id, const char *model, const char *channel, const char *value);
void bsp_component_on_event_model(int driver_id, const char *model, int event, bsp_event_cb_t handler);
void bsp_component_power(int driver_id, int action, const char *pin, const char *bus, const char *address, unsigned duration_ms);
void bsp_component_power_model(int driver_id, const char *model, int action, const char *pin, const char *bus, const char *address, unsigned duration_ms);

/* MCU 低功耗与唤醒：mode 0=SLEEP 1=STOP 2=STANDBY 3=WFI；wake 0=GPIO 1=RTC 2=UART 3=ANY；edge 0=上升沿 1=下降沿 2=双边沿 */
void bsp_mcu_low_power_enter(int mode, int wake_source, int edge, const char *wake_pin, unsigned duration_ms, int restore_clock);


/* 信号发生 / 示波器 / FFT / 功耗仪 */
#define BSP_WAVE_SINE 0
#define BSP_WAVE_COSINE 1
#define BSP_WAVE_SQUARE 2
#define BSP_WAVE_TRIANGLE 3
#define BSP_WAVE_SAWTOOTH 4
#define BSP_WAVE_FOURIER_SQUARE 5
#define BSP_WAVE_FOURIER_TRIANGLE 6
#define BSP_WAVE_FOURIER_SAWTOOTH 7
#define BSP_WAVE_FOURIER_CUSTOM 8

#define BSP_SCOPE_TRIG_SOFT 0
#define BSP_SCOPE_TRIG_RISING 1
#define BSP_SCOPE_TRIG_FALLING 2

void bsp_pwm_update(const char *timer, const char *channel, const char *pin, int hz, int duty);
void bsp_pwm_stop(const char *timer, const char *channel);
void bsp_wave_start(const char *timer, const char *channel, const char *pin, int waveform, int freq_hz, int carrier_hz, int harmonics, int amp_pct, int bias_pct, int phase_deg);
void bsp_wave_update(int freq_hz, int amp_pct, int bias_pct, int phase_deg);
void bsp_wave_stop(void);
void bsp_fourier_set_coeff(int harmonic, int cos_x1000, int sin_x1000);
void bsp_scope_capture(const char *instance, int channel, int sample_count, int sample_rate_hz, int trigger, int trigger_level_pct);
void bsp_scope_measure(int vref_mv, int vdiv_x10);
int  bsp_scope_metric(int metric);
void bsp_scope_fft(int sample_rate_hz);
void bsp_scope_render_bitmap(uint8_t *buf, int w, int h);
void bsp_scope_uart_dump(const char *instance, int max_points);
void bsp_power_init(int v_channel, int i_channel, int vref_mv, int vdiv_x10, int i_mv_per_a, int i_zero_pct, int sample_count, int sample_rate_hz);
void bsp_power_measure(void);
int  bsp_power_metric(int metric);
void bsp_power_reset(void);


/* 独立按键与矩阵键盘：bsp_key.c（非阻塞扫描 + 软件消抖） */
#define BSP_KEY_EVENT_NONE 0
#define BSP_KEY_EVENT_DOWN 1
#define BSP_KEY_EVENT_UP 2
#define BSP_KEY_EVENT_SHORT 3
#define BSP_KEY_EVENT_LONG 4
#define BSP_KEY_EVENT_DOUBLE 5
void bsp_key_init(int index, const char *pin, int active_high, int pull_mode, unsigned debounce_ms, unsigned long_ms, unsigned double_ms);
void bsp_key_scan(void);
int  bsp_key_read(int index);
int  bsp_key_event(int index);
int  bsp_key_hold_ms(int index);
int  bsp_key_last_ms(int index);
int  bsp_key_click_count(int index);
int  bsp_key_combo(const char *keys);
void bsp_keypad_init(const char *rows, const char *cols, int active_high, unsigned debounce_ms, unsigned long_ms, unsigned double_ms);
void bsp_keypad_scan(void);
int  bsp_keypad_metric(int metric);

/* MaixCam 单目测距帧解析：bsp_vision.c */
void bsp_vision_range_reset(void);
int  bsp_vision_range_poll(const char *instance, int *dist_x100, int *width, int *height);
/* 双路 UART TDS 水质传感器：bsp_tds.c */
void bsp_tds_dual_send(const char *instance);
int  bsp_tds_dual_poll(const char *instance, int *tds1, int *tds2, int *temp1, int *temp2);

/* 陶晶驰 TJC 串口屏：bsp_tjc.c（每条指令自动追加 0xFF 0xFF 0xFF） */
void bsp_tjc_text(const char *instance, const char *obj, const char *text);
void bsp_tjc_num(const char *instance, const char *obj, int value);
void bsp_tjc_pic(const char *instance, const char *obj, int pic);
void bsp_tjc_cmd(const char *instance, const char *cmd);

/* nRF24L01 可靠链路：bsp_rf24.c（CRC16 帧、ACK、重试、节点表、心跳超时） */
void bsp_rf24_link_init(int role, int node_id, const char *spi, const char *sck, const char *mosi, const char *miso, const char *cs, const char *ce, int channel);
int  bsp_rf24_link_send(int node_id, int type, int d1, int d2, int d3, int d4);
int  bsp_rf24_link_poll(void);
int  bsp_rf24_link_value(int node, int field);
int  bsp_rf24_link_node_online(int node);
int  bsp_rf24_link_node_signal(int node);
int  bsp_rf24_link_last_node(void);
int  bsp_rf24_link_last_seq(void);
int  bsp_rf24_link_last_type(void);
int  bsp_rf24_link_last_flags(void);
int  bsp_rf24_link_last_d(int index);
int  bsp_rf24_link_miss_count(void);
int  bsp_rf24_link_last_ack(void);


/* ESP-IDF WiFi / HTTP / cJSON / LVGL：bsp_esp_idf.c（桌面仿真由 bsp_stm32.c 提供） */
int  bsp_wifi_sta_connect(const char *ssid, const char *password, int timeout_ms);
int  bsp_http_request(const char *method, const char *url, const char *body, int timeout_ms, char *response, int response_size);
int  bsp_json_get_string(const char *json, const char *path, char *out, int out_len, const char *after, const char *until);
int  bsp_json_get_number(const char *json, const char *path);
void bsp_lvgl_init(int width, int height, int spi_host, int sck, int mosi, int cs, int dc, int rst, int bl,
                    int pclk_khz, int gap_x, int gap_y, int invert, int swap_xy, int mirror_x, int mirror_y, int buf_lines);
void bsp_lvgl_image_create(const char *name, const char *asset, int x, int y);
void bsp_lvgl_label_create(const char *name, const char *text, int x, int y, const char *font,
                            unsigned int color, unsigned int bg_color, int bg_opa, int pad);
void bsp_lvgl_label_set_text(const char *name, const char *text);

/* ESP-WIFI-MESH / ESP-BLE-MESH（ESP-IDF 导出与 PC 模拟宿主） */
int bsp_wifimesh_init(const char *mesh_id, int channel, const char *router_ssid, const char *router_password,
                       const char *ap_password, int fixed_root, int max_layer, int timeout_ms);
int bsp_wifimesh_send(const char *data, int len, int target_mode, const char *target_mac);
int bsp_wifimesh_poll(void);
int bsp_wifimesh_copy_msg(char *out, int out_len);
int bsp_wifimesh_copy_src(char *out, int out_len);
int bsp_wifimesh_read(int field);
int bsp_ble_mesh_init(int role, const char *device_name, int led_gpio, int relay, int ttl);
int bsp_ble_mesh_server_set(int onoff, int publish);
int bsp_ble_mesh_client_set(int target, int onoff, int ack, int ttl);
int bsp_ble_mesh_read(int field);
#endif /* BSP_HAL_H */
