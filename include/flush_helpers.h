#pragma once
#include "board.h"

namespace board
{
    void flush_rect_tft(uint16_t *src, Arduino_TFT *tft, int16_t x, int16_t y, int16_t w, int16_t h, int16_t stride = board::stride);
    void flush_rect_rgb(uint16_t *src, Arduino_RGB_Display *rgb, int16_t x, int16_t y, int16_t w, int16_t h, int16_t stride = board::stride);
}
