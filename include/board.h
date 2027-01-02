#pragma once
#include <Arduino_GFX_Library.h>

namespace board
{
  extern const char *const board_name;
  extern const bool is_round;
  extern const int16_t stride; //pixels
  inline constexpr bool auto_flush = false;
  Arduino_GFX *init_display(); // build the bus/panel, return the GFX object
  void set_backlight(uint8_t level);
  // flush_rect() is in board because different screens flush differently based on interface
  void flush_rect(uint16_t *src, int16_t x, int16_t y, int16_t w, int16_t h, int16_t stride = board::stride);
}
