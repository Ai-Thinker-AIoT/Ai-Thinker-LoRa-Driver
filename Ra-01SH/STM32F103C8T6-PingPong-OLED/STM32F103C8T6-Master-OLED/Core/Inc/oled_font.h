/* OLED 中英文点阵字库（按工程实际使用的字号和字符按需生成） */
#ifndef OLED_FONT_H
#define OLED_FONT_H

#include <stdint.h>

#define OLED_FONT_HAS_16 1

typedef struct {
    uint32_t codepoint;
    uint8_t width;
    uint8_t height;
    uint8_t bytes_per_row;
    const uint8_t *pixels;
} oled_glyph_t;

extern const oled_glyph_t oled_font_16[];
extern const int oled_font_16_count;

const oled_glyph_t *oled_font_lookup(uint32_t codepoint, int font_size);

#endif /* OLED_FONT_H */
