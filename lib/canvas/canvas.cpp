#include "canvas.h"

namespace canvas 
{
    Arduino_GFX*& GFX;
    struct DirtyRect {
        int16_t x1, y1, x2, y2;
        bool dirty = false;

        void add(int16_t x, int16_t y, int16_t w, int16_t h) {
            if (x <= 0 || y <= 0 || w <=0 || h <= 0){ //invalid?
                return;
            }

            if(!dirty){
                x1 = x; y1 = y; x2 = x + w; y2 = y + h;
                dirty = true;
                return;
            } else {
                x1 = min(x1, x);
                y1 = min(y1, y);
                if (x + w > GFX->width() - 1){
                    x2 = GFX->width() - 1;
                } else {
                    x2 = max(x2, static_cast<int16_t>(x + w));
                }
                if (y + h > GFX->height() - 1){
                    y2 = GFX->height() - 1;
                } else {
                    y2 = max(y2, static_cast<int16_t>(y2, y + h));
                }
                return;
            }
        }

        void clear() { dirty = false; }
    };
}
