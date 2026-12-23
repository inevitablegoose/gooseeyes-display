#pragma once
#include <Arduino_GFX_Library.h>

struct PanelDesc
{
  const char *id; // "qualia_2.1_round_480"
  uint16_t width, height;
  bool round;
};

struct BoardInfo
{
  const char *name;
};

namespace board
{
  extern const BoardInfo &info;
  extern PanelDesc &panel;
  Arduino_GFX *init_display(); // build the bus/panel, return the GFX object
  void set_panel(char *panel_id);
  void set_backlight(uint8_t level);
}
