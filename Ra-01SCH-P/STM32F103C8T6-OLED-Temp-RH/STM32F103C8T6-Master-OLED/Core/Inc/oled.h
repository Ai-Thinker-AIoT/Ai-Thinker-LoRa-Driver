/* OLED 显示驱动（SSD1306 / SH1106，I2C / SPI 通用） */
#ifndef OLED_H
#define OLED_H

#ifdef __cplusplus
extern "C" {
#endif

void oled_instance_select(int slot);
void oled_set_pins(const char *scl, const char *sda, const char *sck, const char *mosi, const char *miso, const char *cs);
void oled_set_i2c_speed(int hz);
void oled_set_i2c_mode(int mode);
void oled_init(const char *interface, const char *bus, const char *address, int width, int height, const char *driver);
void oled_clear(void);
void oled_flush(void);
void oled_show_text(int line, const char *text, int font_size);
void oled_show_text_col(int line, int col, const char *text, int font_size);
void oled_show_text_center(int line, const char *text, int font_size);
void oled_show_number(int line, int value);
void oled_show_number_font(int line, int value, int font_size);
void oled_show_image(int x, int y, int w, int h, const unsigned char *bmp_data);
void oled_invert(int invert);
void oled_power(int on);
void oled_set_contrast(int contrast);

#ifdef __cplusplus
}
#endif

#endif /* OLED_H */
