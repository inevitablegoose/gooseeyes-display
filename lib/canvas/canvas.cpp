#include "canvas.h"

namespace canvas 
{
    int16_t width;
    int16_t height;
    Arduino_GFX* display = nullptr;
    Arduino_GFX* framebuffer = nullptr;
    dirty_rect dirtyBox;

    Arduino_GFX* init_framebuffer(){
        return new Arduino_Canvas(display->width() /* width */, display->height() /* height */, display);
    }

    void flush_all(){
        framebuffer->flush(); // copies the canvas into the display's framebuffer
        display->flush();     // with auto_flush off, RGB displays need this to write the CPU cache back to PSRAM
    }
    
    void dirty_rect::add(int16_t x, int16_t y, int16_t w, int16_t h) {
            if (w <=0 || h <= 0){ //invalid?
                return;
            }
            if (x < 0){
                w += x;
                x = 0;
            }
            if (y < 0){
                h += y;
                y = 0;
            }

            if(!dirty){
                x1 = x; y1 = y; x2 = x + w; y2 = y + h;
                dirty = true;
                return;
            } else {
                x1 = min(x1, x);
                y1 = min(y1, y);
                if (x + w > display->width()){
                    x2 = display->width();
                } else {
                    x2 = max(x2, static_cast<int16_t>(x + w));
                }
                if (y + h > display->height()){
                    y2 = display->height();
                } else {
                    y2 = max(y2, static_cast<int16_t>(y + h));
                }
                return;
            }
    }

    void dirty_rect::clear() { dirty = false; }
}

