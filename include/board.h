#pragma once
#include <Arduino_GFX_Library.h>
namespace board
{
  extern const char *const board_name;
  extern const bool is_round;
  Arduino_GFX *init_display(); // build the bus/panel, return the GFX object
  void set_backlight(uint8_t level);
}
