/**
  ******************************************************************************
  * @file    oledfont.h
  * @brief   SSD1306 ASCII 字库声明
  ******************************************************************************
  * 字模数据来自 LIN3501/Inverted_Pendulum 工程，索引方式：
  *   glyph_index = (unsigned char)ch - ' '。
  ******************************************************************************
  */

#ifndef OLEDFONT_H
#define OLEDFONT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* 6x8 字库包含 ASCII 0x20~0x7B（92 个字符） */
#define OLED_FONT6_GLYPHS       92U
/* 8x16 字库包含 ASCII 0x20~0x7D（94 个字符） */
#define OLED_FONT8X16_GLYPHS    94U

extern const uint8_t F6x8[OLED_FONT6_GLYPHS][6];
extern const uint8_t F8X16[OLED_FONT8X16_GLYPHS * 16U];

#ifdef __cplusplus
}
#endif

#endif /* OLEDFONT_H */
