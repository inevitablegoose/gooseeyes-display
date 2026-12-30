#pragma once
#include "board.h"

namespace canvas
{
    extern int16_t width;
    extern int16_t height;
    extern Arduino_GFX* display; //we pass board::init_display() to this
    extern Arduino_GFX* framebuffer; //init_framebuffer() is passed after display is initialized

    Arduino_GFX* init_framebuffer();
    void flush_all();
    //there's board::flush_dirty_rect to note too

    // this is a bounding box surrounding all changes to the canvas
    // we just have one that surround everything
    // TODO: array of dirty rects so large changes are split up?
    struct dirty_rect{
        int16_t x1 = 0, y1 = 0, x2 = 0, y2 = 0; //default values that will be thrown away
        bool dirty = false;
        void add(int16_t x, int16_t y, int16_t w, int16_t h);
        void clear();
    };
    extern dirty_rect dirtyBox;
}
