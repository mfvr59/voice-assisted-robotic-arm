// Modified from https://github.com/Matiasus/SSD1306/blob/master/lib/ssd1306.c
#include "ssd1306.h"
#include "fonts.h"
#include <string.h>

static uint8_t SSD1306_Buffer[SSD1306_WIDTH * SSD1306_HEIGHT / 8];
static uint8_t current_x = 0;
static uint8_t current_y = 0;

static uint16_t ssd1306_dev_addr = SSD1306_ADDR;

static void ssd1306_WriteCommand(uint8_t cmd) {
    uint8_t data[2] = {0x00, cmd};
    HAL_I2C_Master_Transmit(&hi2c1, ssd1306_dev_addr, data, 2, HAL_MAX_DELAY);
}

static void ssd1306_WriteData(uint8_t* data, size_t size) {
    uint8_t d[SSD1306_WIDTH+1];
    d[0] = 0x40;
    memcpy(&d[1], data, size);
    HAL_I2C_Master_Transmit(&hi2c1, ssd1306_dev_addr, d, size+1, HAL_MAX_DELAY);
}

void ssd1306_Init(void) {
    HAL_Delay(100);
    /* probe for correct address variant (7-bit vs 8-bit HAL usage) */
    uint16_t candidates[3] = {SSD1306_ADDR, (uint16_t)(SSD1306_ADDR >> 1), (uint16_t)(SSD1306_ADDR << 1)};
    for (int i = 0; i < 3; ++i) {
        if (HAL_I2C_IsDeviceReady(&hi2c1, candidates[i], 3, 50) == HAL_OK) {
            ssd1306_dev_addr = candidates[i];
            break;
        }
    }
    ssd1306_WriteCommand(0xAE); // Display off
    ssd1306_WriteCommand(0xD5); ssd1306_WriteCommand(0x80);
    ssd1306_WriteCommand(0xA8); ssd1306_WriteCommand(0x3F);
    ssd1306_WriteCommand(0xD3); ssd1306_WriteCommand(0x00);
    ssd1306_WriteCommand(0x40);
    ssd1306_WriteCommand(0x8D); ssd1306_WriteCommand(0x14);
    ssd1306_WriteCommand(0x20); ssd1306_WriteCommand(0x00);
    ssd1306_WriteCommand(0xA1);
    ssd1306_WriteCommand(0xC8);
    ssd1306_WriteCommand(0xDA); ssd1306_WriteCommand(0x12);
    ssd1306_WriteCommand(0x81); ssd1306_WriteCommand(0xCF);
    ssd1306_WriteCommand(0xD9); ssd1306_WriteCommand(0xF1);
    ssd1306_WriteCommand(0xDB); ssd1306_WriteCommand(0x40);
    ssd1306_WriteCommand(0xA4);
    ssd1306_WriteCommand(0xA6);
    ssd1306_WriteCommand(0xAF); // Display ON
    ssd1306_Fill(0x00);
    ssd1306_UpdateScreen();
}

void ssd1306_Fill(uint8_t color) {
    memset(SSD1306_Buffer, color ? 0xFF : 0x00, sizeof(SSD1306_Buffer));
}

void ssd1306_UpdateScreen(void) {
    for (uint8_t page = 0; page < 8; page++) {
        ssd1306_WriteCommand(0xB0 + page);
        ssd1306_WriteCommand(0x00);
        ssd1306_WriteCommand(0x10);
        ssd1306_WriteData(&SSD1306_Buffer[SSD1306_WIDTH * page], SSD1306_WIDTH);
    }
}


void ssd1306_SetCursor(uint8_t x, uint8_t y) {
    if (x >= SSD1306_WIDTH) x = 0;
    if (y >= SSD1306_HEIGHT) y = 0;
    current_x = x;
    current_y = y;
}

void ssd1306_WriteChar(char ch) {
    if (ch < 32 || ch > 126)
        ch = ' ';

    const uint8_t width = Font5x7.width;
    const uint8_t height = Font5x7.height;
    const uint8_t *data = Font5x7.data;

    uint16_t char_index = (ch - 32) * width;

    /* prevent writing outside buffer */
    if (current_x + width >= SSD1306_WIDTH) {
        current_x = 0;
        current_y += height + 1;
        if (current_y >= SSD1306_HEIGHT) current_y = 0;
    }

    for (uint8_t i = 0; i < width; i++) {
        uint8_t line = data[char_index + i];
        for (uint8_t j = 0; j < height; j++) {
            uint16_t buf_index = (current_x + i) + ((current_y + j) / 8) * SSD1306_WIDTH;
            if (buf_index >= sizeof(SSD1306_Buffer)) continue;
            if (line & (1 << j)) {
                SSD1306_Buffer[buf_index] |= 1 << ((current_y + j) % 8);
            } else {
                SSD1306_Buffer[buf_index] &= ~(1 << ((current_y + j) % 8));
            }
        }
    }

    current_x += width + 1; // Space between characters
}

void ssd1306_WriteString(const char* str) {
    while (*str) ssd1306_WriteChar(*str++);
}

void ssd1306_DrawStringAt(int16_t x, uint8_t y, const char* str) {
    uint8_t width = Font5x7.width;
    while (*str) {
        char ch = *str++;
        if (ch < 32 || ch > 126) ch = ' ';
        uint16_t char_index = (ch - 32) * width;

        for (uint8_t i = 0; i < width; i++) {
            uint8_t line = Font5x7.data[char_index + i];
            int16_t draw_x = x + i;
            if (draw_x < - (int16_t)width) continue; // All the way left
            if (draw_x >= SSD1306_WIDTH) break; // All the way right
            for (uint8_t j = 0; j < Font5x7.height; j++) {
                if (draw_x >= 0 && draw_x < SSD1306_WIDTH) {
                    uint16_t buf_index = (draw_x) + ((y + j) / 8) * SSD1306_WIDTH;
                    if (buf_index >= sizeof(SSD1306_Buffer)) continue;
                    if (line & (1 << j)) {
                        SSD1306_Buffer[buf_index] |= 1 << ((y + j) % 8);
                    } else {
                        SSD1306_Buffer[buf_index] &= ~(1 << ((y + j) % 8));
                    }
                }
            }
        }

        x += width + 1; // Advance to next char start
    }
}
