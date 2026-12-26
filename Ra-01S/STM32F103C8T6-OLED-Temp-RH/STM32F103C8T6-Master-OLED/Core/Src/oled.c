/* OLED 显示驱动：内置 8x8 / 16x16 点阵渲染与 SSD1306 初始化 */
#include "oled.h"
#include "oled_font.h"
#include "bsp_hal.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* 显存尺寸由工程中 oled.init 的最大分辨率决定（支持自定义屏幕尺寸）。 */
#define OLED_FB_WIDTH 128
#define OLED_FB_HEIGHT 64
#define OLED_FB_PAGES ((OLED_FB_HEIGHT + 7) / 8)

typedef struct {
    const char *bus;
    const char *scl;
    const char *sda;
    const char *sck;
    const char *mosi;
    const char *miso;
    const char *cs;
    int addr;
    int spi;
    int i2c_speed;
    int i2c_mode;
    int width;
    int height;
    unsigned char fb[OLED_FB_PAGES * OLED_FB_WIDTH];
} oled_ctx_t;

static oled_ctx_t g_oled_ctx[8];
static int g_oled_inited[8];
static int g_oled_slot = 0;
static oled_ctx_t *g_oled = &g_oled_ctx[0];
#define g_oled_bus (g_oled->bus)
#define g_oled_scl (g_oled->scl)
#define g_oled_sda (g_oled->sda)
#define g_oled_sck (g_oled->sck)
#define g_oled_mosi (g_oled->mosi)
#define g_oled_miso (g_oled->miso)
#define g_oled_cs (g_oled->cs)
#define g_oled_addr (g_oled->addr)
#define g_oled_spi (g_oled->spi)
#define g_oled_i2c_speed (g_oled->i2c_speed)
#define g_oled_i2c_mode (g_oled->i2c_mode)
#define g_oled_width (g_oled->width)
#define g_oled_height (g_oled->height)
#define g_oled_fb (g_oled->fb)

void oled_instance_select(int slot)
{
    if (slot < 0) slot = 0;
    if (slot >= 8) slot = 7;
    g_oled_slot = slot;
    g_oled = &g_oled_ctx[slot];
    if (!g_oled_inited[slot]) {
        g_oled_bus = "I2C1";
        g_oled_scl = "";
        g_oled_sda = "";
        g_oled_sck = "";
        g_oled_mosi = "";
        g_oled_miso = "";
        g_oled_cs = "";
        g_oled_addr = 0x3C;
        g_oled_spi = 0;
        g_oled_i2c_speed = 0;
        g_oled_i2c_mode = 0;
        g_oled_width = OLED_FB_WIDTH;
        g_oled_height = OLED_FB_HEIGHT;
        memset(g_oled_fb, 0, sizeof(g_oled_fb));
        g_oled_inited[slot] = 1;
    }
}

void oled_set_pins(const char *scl, const char *sda, const char *sck, const char *mosi, const char *miso, const char *cs)
{
    if (!g_oled_inited[g_oled_slot]) oled_instance_select(g_oled_slot);
    g_oled->scl = (scl && scl[0]) ? scl : "";
    g_oled->sda = (sda && sda[0]) ? sda : "";
    g_oled->sck = (sck && sck[0]) ? sck : "";
    g_oled->mosi = (mosi && mosi[0]) ? mosi : "";
    g_oled->miso = (miso && miso[0]) ? miso : "";
    g_oled->cs = (cs && cs[0]) ? cs : "";
}

void oled_set_i2c_speed(int hz)
{
    if (!g_oled_inited[g_oled_slot]) oled_instance_select(g_oled_slot);
    g_oled->i2c_speed = hz > 0 ? hz : 0;
}

/* mode: 0 = follow bus setting, 1 = force hardware I2C, 2 = force software I2C */
void oled_set_i2c_mode(int mode)
{
    if (!g_oled_inited[g_oled_slot]) oled_instance_select(g_oled_slot);
    g_oled->i2c_mode = (mode == 1 || mode == 2) ? mode : 0;
}

static void oled_ensure(void)
{
    if (!g_oled_inited[g_oled_slot]) oled_instance_select(g_oled_slot);
}

static void oled_write_cmds(const unsigned char *cmds, int len)
{
    int i;
    if (!cmds || len <= 0) return;
    oled_ensure();
    if (g_oled_spi) {
        bsp_spi_transfer(g_oled_bus, 0x00);
        for (i = 0; i < len; ++i) bsp_spi_transfer(g_oled_bus, cmds[i]);
    } else {
        bsp_i2c_write_bytes(g_oled_bus, g_oled_addr, 0x00, cmds, len);
    }
}

static void oled_write_data(const unsigned char *data, int len)
{
    int i;
    if (!data || len <= 0) return;
    oled_ensure();
    if (g_oled_spi) {
        bsp_spi_transfer(g_oled_bus, 0x40);
        for (i = 0; i < len; ++i) bsp_spi_transfer(g_oled_bus, data[i]);
    } else {
        bsp_i2c_write_bytes(g_oled_bus, g_oled_addr, 0x40, data, len);
    }
}

static void oled_cmd(unsigned char c)
{
    oled_write_cmds(&c, 1);
}

void oled_clear(void)
{
    oled_ensure();
    memset(g_oled_fb, 0, sizeof(g_oled_fb));
}

static void oled_flush_pages(int first, int last)
{
    int pages = (g_oled_height + 7) / 8;
    int page;
    int width;
    oled_ensure();
    if (pages > OLED_FB_PAGES) pages = OLED_FB_PAGES;
    if (pages < 1) pages = 1;
    if (first < 0) first = 0;
    if (last >= pages) last = pages - 1;
    if (first > last) return;
    width = g_oled_width;
    if (width > OLED_FB_WIDTH) width = OLED_FB_WIDTH;
    if (width < 1) width = 1;
    for (page = first; page <= last; ++page) {
        unsigned char cmds[3];
        cmds[0] = (unsigned char)(0xB0 | (page & 0x0F));
        cmds[1] = 0x00;
        cmds[2] = 0x10;
        oled_write_cmds(cmds, 3);
        oled_write_data(&g_oled_fb[page * OLED_FB_WIDTH], width);
    }
}

void oled_flush(void)
{
    int pages = (g_oled_height + 7) / 8;
    if (pages > OLED_FB_PAGES) pages = OLED_FB_PAGES;
    if (pages < 1) pages = 1;
    oled_flush_pages(0, pages - 1);
}

/* 硬件反色显示：0xA7 反色，0xA6 正常；不改变显存内容。 */
void oled_invert(int invert)
{
    oled_ensure();
    oled_cmd(invert ? 0xA7 : 0xA6);
}

/* 硬件显示开关：0xAF 开启显示，0xAE 关闭显示（GDDRAM 内容保留）。 */
void oled_power(int on)
{
    oled_ensure();
    oled_cmd(on ? 0xAF : 0xAE);
}

/* 对比度/亮度：0x81 后跟 0~255 对比度值。 */
void oled_set_contrast(int contrast)
{
    if (contrast < 0) contrast = 0;
    if (contrast > 255) contrast = 255;
    oled_ensure();
    oled_cmd(0x81);
    oled_cmd((unsigned char)contrast);
}

void oled_init(const char *interface, const char *bus, const char *address, int width, int height, const char *driver)
{
    static const unsigned char seq[] = {
        0xAE, 0x20, 0x02, 0xB0, 0xC8, 0x00, 0x10, 0x40, 0x81, 0xCF,
        0xA1, 0xA6, 0xA8, 0x3F, 0xA4, 0xD3, 0x00, 0xD5, 0x80, 0xD9,
        0xF1, 0xDA, 0x12, 0xDB, 0x40, 0x8D, 0x14
    };
    int speed;
    int mode;
    oled_ensure();
    if (bus && bus[0]) g_oled_bus = bus;
    if (address && address[0]) g_oled_addr = (int)strtol(address, NULL, 0);
    if (address && address[0] == 0) g_oled_addr = 0x3C;
    g_oled_spi = 0;
    if ((interface && strstr(interface, "SPI")) || (bus && strstr(bus, "SPI"))) g_oled_spi = 1;
    if (width > 0) g_oled_width = width > OLED_FB_WIDTH ? OLED_FB_WIDTH : width;
    if (height > 0) g_oled_height = height > OLED_FB_HEIGHT ? OLED_FB_HEIGHT : height;
    /* 0 = follow the i2c.init speed when the bus is already configured;
     * otherwise the BSP defaults to 400 kHz (the historical OLED default). */
    speed = g_oled_i2c_speed;
    g_oled_i2c_speed = 0;
    mode = g_oled_i2c_mode;
    g_oled_i2c_mode = 0;
    if (g_oled_spi) bsp_spi_init(g_oled_bus, g_oled_sck, g_oled_mosi, g_oled_miso, g_oled_cs);
    else {
        if (mode == 1 || mode == 2) bsp_i2c_set_mode(g_oled_bus, mode);
        bsp_i2c_init(g_oled_bus, speed, g_oled_scl, g_oled_sda);
    }
    if (driver && strstr(driver, "SH1106")) {
        oled_cmd(0xAE);
        oled_clear();
        oled_flush();
        oled_cmd(0xAF);
    } else {
        oled_write_cmds(seq, (int)sizeof(seq));
        oled_clear();
        oled_flush();
        oled_cmd(0xAF);
    }
}

static void oled_set_pixel(int x, int y, int on)
{
    if (x < 0 || y < 0 || x >= g_oled_width || y >= g_oled_height) return;
    if (x >= OLED_FB_WIDTH || y >= OLED_FB_HEIGHT) return;
    if (on) g_oled_fb[(y / 8) * OLED_FB_WIDTH + x] |= (unsigned char)(1u << (y % 8));
    else g_oled_fb[(y / 8) * OLED_FB_WIDTH + x] &= (unsigned char)~(1u << (y % 8));
}

static void oled_clear_band(int y, int h)
{
    int yy, xx;
    for (yy = y; yy < y + h; ++yy) {
        for (xx = 0; xx < g_oled_width; ++xx) oled_set_pixel(xx, yy, 0);
    }
}

static uint32_t oled_utf8_next(const unsigned char **pp)
{
    const unsigned char *p = *pp;
    uint32_t cp;
    if (!p || !*p) return 0;
    if (*p < 0x80) {
        cp = *p++;
    } else if ((*p & 0xE0) == 0xC0 && p[1]) {
        cp = ((uint32_t)(p[0] & 0x1F) << 6) | (uint32_t)(p[1] & 0x3F);
        p += 2;
    } else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
        cp = ((uint32_t)(p[0] & 0x0F) << 12) | ((uint32_t)(p[1] & 0x3F) << 6) | (uint32_t)(p[2] & 0x3F);
        p += 3;
    } else if ((*p & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) {
        cp = ((uint32_t)(p[0] & 0x07) << 18) | ((uint32_t)(p[1] & 0x3F) << 12) | ((uint32_t)(p[2] & 0x3F) << 6) | (uint32_t)(p[3] & 0x3F);
        p += 4;
    } else {
        p++;
        cp = '?';
    }
    *pp = p;
    return cp;
}

static int oled_text_line_width(const char *text, int font_size)
{
    const unsigned char *p = (const unsigned char *)(text ? text : "");
    int w = 0;
    while (p && *p) {
        uint32_t cp = oled_utf8_next(&p);
        const oled_glyph_t *g;
        if (cp == '\r') continue;
        if (cp == '\n') break;
        if (cp == '\t') { w += 36; continue; }
        if (cp == ' ') { w += 9; continue; }
        g = oled_font_lookup(cp, font_size >= 16 ? 16 : 8);
        if (!g) g = oled_font_lookup('?', font_size >= 16 ? 16 : 8);
        if (!g) continue;
        w += g->width + 1;
    }
    return w > 0 ? w - 1 : 0;
}

static void oled_mark_pages(int y, int h, int *min_page, int *max_page)
{
    int p0, p1;
    if (h <= 0) return;
    if (y < 0) { h += y; y = 0; }
    if (y + h > g_oled_height) h = g_oled_height - y;
    if (h <= 0) return;
    p0 = y / 8;
    p1 = (y + h - 1) / 8;
    if (p0 < *min_page) *min_page = p0;
    if (p1 > *max_page) *max_page = p1;
}

static void oled_draw_text(int line, int col, int center, const char *text, int font_size)
{
    const unsigned char *p = (const unsigned char *)(text ? text : "");
    int rowH = (font_size >= 16) ? 16 : 8;
    int y = (line > 0 ? line - 1 : 0) * rowH;
    int x = col;
    int line_full = 0;
    int min_page = OLED_FB_PAGES, max_page = -1;
    if (y + rowH > g_oled_height) y = g_oled_height - rowH;
    if (y < 0) y = 0;
    if (center) {
        x = (g_oled_width - oled_text_line_width(text, font_size)) / 2;
        if (x < 0) x = 0;
    }
    if (x < 0) x = 0;
    oled_clear_band(y, rowH);
    oled_mark_pages(y, rowH, &min_page, &max_page);
    while (p && *p) {
        uint32_t cp = oled_utf8_next(&p);
        const oled_glyph_t *g;
        int gy, gx;
        if (cp == '\r') continue;
        if (cp == '\n') {
            /* 多行文本：换到下一行并清空该行区域，超出屏幕底部则停止。 */
            y += rowH;
            x = center ? 0 : col;
            line_full = 0;
            if (y + rowH > g_oled_height) break;
            oled_clear_band(y, rowH);
            oled_mark_pages(y, rowH, &min_page, &max_page);
            continue;
        }
        if (line_full) continue;
        if (cp == '\t') {
            x += 36;
            if (x >= g_oled_width) line_full = 1;
            continue;
        }
        if (cp == ' ') {
            x += 9;
            if (x >= g_oled_width) line_full = 1;
            continue;
        }
        g = oled_font_lookup(cp, font_size >= 16 ? 16 : 8);
        if (!g) g = oled_font_lookup('?', font_size >= 16 ? 16 : 8);
        if (!g) continue;
        if (x + g->width > g_oled_width) {
            line_full = 1;
            continue;
        }
        for (gy = 0; gy < g->height; ++gy) {
            for (gx = 0; gx < g->width; ++gx) {
                int pixbit = (g->pixels[gy * g->bytes_per_row + gx / 8] >> (7 - (gx % 8))) & 1;
                if (pixbit) oled_set_pixel(x + gx, y + gy, 1);
            }
        }
        x += g->width + 1;
    }
    if (max_page >= min_page) oled_flush_pages(min_page, max_page);
}

void oled_show_text(int line, const char *text, int font_size)
{
    oled_draw_text(line, 0, 0, text, font_size);
}

void oled_show_text_col(int line, int col, const char *text, int font_size)
{
    oled_draw_text(line, col, 0, text, font_size);
}

void oled_show_text_center(int line, const char *text, int font_size)
{
    oled_draw_text(line, 0, 1, text, font_size);
}

void oled_show_number_font(int line, int value, int font_size)
{
    char buf[24];
    snprintf(buf, sizeof(buf), "%d", value);
    oled_show_text(line, buf, font_size);
}

void oled_show_number(int line, int value)
{
    oled_show_number_font(line, value, 16);
}

/* 显示 1-bit 位图：逐行式，MSB 在左，stride = (w + 7) / 8。
 * 位图矩形内同时写入 1（点亮）和 0（熄灭），矩形外保持原显存内容。 */
void oled_show_image(int x, int y, int w, int h, const unsigned char *bmp_data)
{
    int stride;
    int row, col;
    if (!bmp_data || w <= 0 || h <= 0) return;
    stride = (w + 7) / 8;
    for (row = 0; row < h; ++row) {
        for (col = 0; col < w; ++col) {
            unsigned char byte = bmp_data[row * stride + col / 8];
            int pixbit = (byte >> (7 - (col % 8))) & 1;
            oled_set_pixel(x + col, y + row, pixbit);
        }
    }
    {
        int y0 = y < 0 ? 0 : y;
        int y1 = y + h;
        if (y1 > g_oled_height) y1 = g_oled_height;
        if (y1 > y0) oled_flush_pages(y0 / 8, (y1 - 1) / 8);
    }
}
