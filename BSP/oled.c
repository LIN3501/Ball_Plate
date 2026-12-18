/**
  ******************************************************************************
  * @file    oled.c
  * @brief   SSD1306 128x64 OLED 驱动实现（I2C1）
  ******************************************************************************
  * 硬件：I2C1 重映射到 PB8=SCL / PB9=SDA，CubeMX 配置为 400kHz，
  *       OLED 从机地址 0x78，控制字节 0x00=命令 / 0x40=数据。
  * 性能：同一行连续字符合并成一次数据事务，避免逐字符定位造成刷屏缓慢。
  * 线程：仅由 UITask 调用（OLED 的唯一所有者）。
  ******************************************************************************
  */

#include "oled.h"
#include "oledfont.h"
#include "i2c.h"
#include "stm32f1xx_hal.h"
#include <stdio.h>

#define OLED_I2C_TIMEOUT_MS     20U
#define OLED_CELL_WIDTH         8U

static void OLED_WriteCommands(const uint8_t *cmd, uint16_t len)
{
    (void)HAL_I2C_Mem_Write(&hi2c1,
                            OLED_I2C_ADDR,
                            0x00U,
                            I2C_MEMADD_SIZE_8BIT,
                            (uint8_t *)cmd,
                            len,
                            OLED_I2C_TIMEOUT_MS);
}

static void OLED_WriteData(const uint8_t *data, uint16_t len)
{
    (void)HAL_I2C_Mem_Write(&hi2c1,
                            OLED_I2C_ADDR,
                            0x40U,
                            I2C_MEMADD_SIZE_8BIT,
                            (uint8_t *)data,
                            len,
                            OLED_I2C_TIMEOUT_MS);
}

static void OLED_SetPageCol(uint8_t page, uint8_t x)
{
    uint8_t cmd[3];

    cmd[0] = (uint8_t)(0xB0U | page);
    cmd[1] = (uint8_t)(x & 0x0FU);
    cmd[2] = (uint8_t)(0x10U | (uint8_t)(x >> 4));
    OLED_WriteCommands(cmd, sizeof(cmd));
}

void OLED_Init(void)
{
    /* 上电稳定 + 页地址模式 + 段/COM 扫描方向 + 升压使能 */
    static const uint8_t init_cmd[] = {
        0xAE,               /* display off */
        0x20, 0x02,         /* page addressing mode */
        0x00, 0x10,         /* column 0 */
        0x40,               /* start line 0 */
        0x81, 0xFF,         /* contrast */
        0xA1,               /* segment remap */
        0xA6,               /* normal display */
        0xA8, 0x3F,         /* multiplex ratio 64 */
        0xC8,               /* COM scan remapped */
        0xD3, 0x00,         /* display offset 0 */
        0xD5, 0x80,         /* clock divide ratio */
        0xD8, 0x05,         /* COM pins configuration */
        0xD9, 0xF1,         /* pre-charge period */
        0xDA, 0x12,         /* COM pins hardware config */
        0xDB, 0x30,         /* VCOMH deselect level */
        0x8D, 0x14,         /* charge pump enable */
        0xAF                /* display on */
    };

    HAL_Delay(200U);
    OLED_WriteCommands(init_cmd, (uint16_t)sizeof(init_cmd));
}

void OLED_Clear(void)
{
    static const uint8_t zero[OLED_WIDTH] = {0};

    for (uint8_t page = 0U; page < (OLED_HEIGHT / 8U); page++)
    {
        OLED_SetPageCol(page, 0U);
        OLED_WriteData(zero, sizeof(zero));
    }
}

static uint8_t OLED_CharIndex(char ch, uint8_t glyph_count)
{
    uint8_t c = (uint8_t)ch;
    uint8_t idx;

    if (c < 0x20U)
    {
        return 0U;                         /* 控制字符按空格显示 */
    }

    idx = (uint8_t)(c - 0x20U);
    if (idx >= glyph_count)
    {
        idx = (uint8_t)('?' - ' ');        /* 字库外的字符显示 '?' */
    }

    return idx;
}

void OLED_ShowString(uint8_t x, uint8_t y, const char *str, uint8_t font_size)
{
    uint8_t line_height = (font_size == 16U) ? 2U : 1U;
    uint8_t data[OLED_WIDTH];

    if (str == NULL || x >= OLED_WIDTH)
    {
        return;
    }

    if ((y + line_height) > (OLED_HEIGHT / 8U))
    {
        return;
    }

    while (*str != '\0')
    {
        uint8_t max_chars = (uint8_t)((OLED_WIDTH - x) / OLED_CELL_WIDTH);
        uint8_t count = 0U;
        const char *next = str;

        if (max_chars == 0U)
        {
            break;
        }

        while ((*next != '\0') && (count < max_chars))
        {
            count++;
            next++;
        }

        if (line_height == 2U)
        {
            /* 8x16 上半页 */
            for (uint8_t i = 0U; i < count; i++)
            {
                uint8_t idx = OLED_CharIndex(str[i], OLED_FONT8X16_GLYPHS);
                for (uint8_t j = 0U; j < 8U; j++)
                {
                    data[(i * 8U) + j] = F8X16[(idx * 16U) + j];
                }
            }
            OLED_SetPageCol(y, x);
            OLED_WriteData(data, (uint16_t)(count * 8U));

            /* 8x16 下半页 */
            for (uint8_t i = 0U; i < count; i++)
            {
                uint8_t idx = OLED_CharIndex(str[i], OLED_FONT8X16_GLYPHS);
                for (uint8_t j = 0U; j < 8U; j++)
                {
                    data[(i * 8U) + j] = F8X16[(idx * 16U) + 8U + j];
                }
            }
            OLED_SetPageCol((uint8_t)(y + 1U), x);
            OLED_WriteData(data, (uint16_t)(count * 8U));
        }
        else
        {
            /* 6x8 字模放到 8x8 字符格，右侧 2 列补 0 */
            for (uint8_t i = 0U; i < count; i++)
            {
                uint8_t idx = OLED_CharIndex(str[i], OLED_FONT6_GLYPHS);
                for (uint8_t j = 0U; j < 6U; j++)
                {
                    data[(i * 8U) + j] = F6x8[idx][j];
                }
                data[(i * 8U) + 6U] = 0U;
                data[(i * 8U) + 7U] = 0U;
            }
            OLED_SetPageCol(y, x);
            OLED_WriteData(data, (uint16_t)(count * 8U));
        }

        str = next;
        if (*str == '\0')
        {
            break;
        }

        x = 0U;
        y = (uint8_t)(y + line_height);
        if ((y + line_height) > (OLED_HEIGHT / 8U))
        {
            break;
        }
    }
}

void OLED_ShowChar(uint8_t x, uint8_t y, char ch, uint8_t font_size)
{
    char buf[2];

    buf[0] = ch;
    buf[1] = '\0';
    OLED_ShowString(x, y, buf, font_size);
}

void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t font_size)
{
    char buf[24];

    if (len > 20U)
    {
        len = 20U;
    }

    (void)snprintf(buf, sizeof(buf), "%*lu", (int)len, (unsigned long)num);
    OLED_ShowString(x, y, buf, font_size);
}
