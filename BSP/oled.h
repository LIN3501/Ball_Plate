/**
  ******************************************************************************
  * @file    oled.h
  * @brief   SSD1306 128x64 OLED（I2C1，地址 0x78）显示库
  ******************************************************************************
  * 坐标约定：
  *   x  —— 像素列，0~127；
  *   y  —— 页地址，0~7（每页 8 像素高），不是像素坐标；
  *   char/font_size —— 8（6x8 字库，固定 8 像素步进）或 16（8x16 字库）。
  * 16 号字占用两页（y 与 y+1），因此 y 需为 0~6。
  ******************************************************************************
  */

#ifndef OLED_H
#define OLED_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define OLED_I2C_ADDR       0x78U   /* 7 位地址 0x3C 左移 1 位 */
#define OLED_WIDTH          128U
#define OLED_HEIGHT         64U

/* 上电初始化；内部含 200ms 延时 */
void OLED_Init(void);
/* 清屏（8 页全写 0） */
void OLED_Clear(void);

/* 显示一个 ASCII 字符；font_size 仅支持 8 / 16，其他值按 8 处理 */
void OLED_ShowChar(uint8_t x, uint8_t y, char ch, uint8_t font_size);

/* 显示 NUL 结尾字符串；超出行宽自动换页，超屏截断 */
void OLED_ShowString(uint8_t x, uint8_t y, const char *str, uint8_t font_size);

/* 右对齐显示无符号整数，占 len 个字符位；前导位用空格填充 */
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t font_size);

#ifdef __cplusplus
}
#endif

#endif /* OLED_H */
