#include "board.h"

namespace canvas
{
    int16_t width;
    int16_t height;

    void flush_all();
    struct dirtyCanvas{
        int16_t x1, y1, x2, y2;
        bool dirty;
        void add(int16_t x, int16_t y, int16_t w, int16_t h);
        void clear();
    };
}
