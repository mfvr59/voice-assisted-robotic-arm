// Modified from https://github.com/Matiasus/SSD1306/blob/master/lib/font.h (MIT License)
#ifndef __FONTS_H__
#define __FONTS_H__

#include "stm32l4xx_hal.h"

typedef struct {
    uint8_t width;
    uint8_t height;
    const uint8_t *data;
} FontDef;

extern FontDef Font5x7;

#endif
