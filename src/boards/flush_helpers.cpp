#include "flush_helpers.h"
namespace board // in namespace board because they support board::flush_rect
{
    // for (QSPI, SPI) screens
    void flush_rect_tft(uint16_t *src, Arduino_TFT *tft, int16_t x, int16_t y, int16_t w, int16_t h, int16_t stride)
    {
        tft->startWrite();
        tft->writeAddrWindow(x, y, w, h);
        for (int16_t r = 0; r < h; r++){
            tft->writePixels(const_cast<uint16_t*>(src + (y + r) * stride + x), w);
        }
        tft->endWrite();
    }
    // for RGB parallel screens
    void flush_rect_rgb(uint16_t *src, Arduino_RGB_Display *rgb, int16_t x, int16_t y, int16_t w, int16_t h, int16_t stride){
        uint16_t *dsp = rgb->getFramebuffer();
        for (int16_t r = 0; r < h; r++){
            uint32_t row_off = (y + r) * stride + x;
            memcpy(dsp + row_off, src + row_off, w * 2);
        }
        Cache_WriteBack_Addr((uint32_t)(dsp + y*stride + x), ((h-1)*stride + w) * 2);
    }
}
