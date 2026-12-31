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
        // clip to the display first, so the stored box never goes off-screen
        if (x < 0){
            w += x;
            x = 0;
        }
        if (y < 0){
            h += y;
            y = 0;
        }
        if (x + w > display->width()){
            w = display->width() - x;
        }
        if (y + h > display->height()){
            h = display->height() - y;
        }
        if (w <= 0 || h <= 0){ // nothing on screen (checked after clipping)
            return;
        }

        if(!dirty){
            x1 = x; y1 = y; x2 = x + w; y2 = y + h;
            dirty = true;
        } else {
            x1 = min(x1, x);
            y1 = min(y1, y);
            x2 = max(x2, static_cast<int16_t>(x + w));
            y2 = max(y2, static_cast<int16_t>(y + h));
        }
    }
    void dirty_rect::clear() { dirty = false; }
    void flush_dirty(){
        if (!dirtyBox.dirty) return; // add() already clipped the box to the display
        uint16_t *src = static_cast<Arduino_Canvas*>(canvas::framebuffer)->getFramebuffer();
        board::flush_rect(src, dirtyBox.x1, dirtyBox.y1, dirtyBox.x2 - dirtyBox.x1, dirtyBox.y2 - dirtyBox.y1);
        dirtyBox.clear();
    }
}

