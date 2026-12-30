#include <Arduino.h>
#include "board.h"
#include "canvas.h"
/* boxtest.cpp
sets up a board (just a waveshare 2.8c for now), then draws rectangles randomly
testing out dirty rectangles and framerate
*/
void drawRect();
void updateDisplay();

void setup()
{
    Serial.begin(115200);
    canvas::display = board::init_display();
    canvas::framebuffer = canvas::init_framebuffer();
    // Arduino_Canvas::begin() also calls display->begin(), so don't begin the display separately
    if (!canvas::framebuffer->begin())
    {
        Serial.println("framebuffer->begin() failed!");
    }
    canvas::framebuffer->fillScreen(RGB565_BLACK);
    board::set_backlight(255);
    canvas::flush_all(); // push the black clear once, whole screen
    randomSeed(analogRead(1));
}

void loop()
{
    drawRect();
    updateDisplay();
}

void drawRect()
{
    int16_t x1 = random(canvas::framebuffer->width() - 2); 
    int16_t y1 = random(canvas::framebuffer->height() - 2);
    int16_t w = random(x1, canvas::framebuffer->width()) - x1;
    int16_t h = random(y1, canvas::framebuffer->height()) - y1;

    uint16_t randColor = RGB565(random(256),random(256),random(256));
    canvas::framebuffer->drawRect(x1, y1, w, h, randColor);
    canvas::dirtyBox.add(x1, y1, w, h);
}

void updateDisplay()
{
    canvas::flush_dirty();
}
