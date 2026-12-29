#pragma once
#include <Arduino_GFX_Library.h>

namespace board
{
  extern const char *const board_name;
  extern const bool is_round;
  inline constexpr bool auto_flush = false;
  Arduino_GFX *init_display(); // build the bus/panel, return the GFX object
  void set_backlight(uint8_t level);
}

namespace canvas
{
  void flush_dirty_rect(); //this is per board because different displays flush differently
}
