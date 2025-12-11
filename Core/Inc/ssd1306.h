#ifndef __SSD1306_H__
#define __SSD1306_H__

#include "main.h"
#include "stm32l4xx_hal.h"

// I2C handle
extern I2C_HandleTypeDef hi2c1;

// Display resolution
#define SSD1306_WIDTH 128
#define SSD1306_HEIGHT 64
#define SSD1306_ADDR 0x78 

// Functions
void ssd1306_Init(void);
void ssd1306_Fill(uint8_t color);
void ssd1306_UpdateScreen(void);
void ssd1306_SetCursor(uint8_t x, uint8_t y);
void ssd1306_WriteChar(char ch);
void ssd1306_WriteString(const char* str);
void ssd1306_DrawStringAt(int16_t x, uint8_t y, const char* str);
#endif
