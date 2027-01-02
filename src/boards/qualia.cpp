#include "board.h"
#include "flush_helpers.h"

// exactly one PANEL_* must be passed as a build flag, e.g. -DPANEL_ROUND_28_480
#if (defined(PANEL_ROUND_21_480) + defined(PANEL_ROUND_28_480) + defined(PANEL_ROUND_40_720) + \
     defined(PANEL_SQUARE_34_480) + defined(PANEL_SQUARE_40_480) + defined(PANEL_SQUARE_40_720) + \
     defined(PANEL_RECT_32_320_820) + defined(PANEL_RECT_37_240_960) + defined(PANEL_RECT_458_320_960)) != 1
#error "Qualia: define exactly one PANEL_* build flag"
#endif

namespace board
{
  #ifdef PANEL_ROUND_21_480
  const char *const board_name = "Adafruit Qualia ESP32-S3 RGB666: 2.1in 480x480 Round";
  const bool is_round = true;
  const int16_t stride = 480;
  #endif
  #ifdef PANEL_ROUND_28_480
  const char *const board_name = "Adafruit Qualia ESP32-S3 RGB666: 2.8in 480x480 Round";
  const bool is_round = true;
  const int16_t stride = 480;
  #endif
  #ifdef PANEL_ROUND_40_720
  const char *const board_name = "Adafruit Qualia ESP32-S3 RGB666: 4.0in 720x720 Round";
  const bool is_round = true;
  const int16_t stride = 720;
  #endif
  #ifdef PANEL_SQUARE_34_480
  const char *const board_name = "Adafruit Qualia ESP32-S3 RGB666: 3.4in 480x480 Square";
  const bool is_round = false;
  const int16_t stride = 480;
  #endif
  #ifdef PANEL_SQUARE_40_480
  const char *const board_name = "Adafruit Qualia ESP32-S3 RGB666: 4.0in 480x480 Square";
  const bool is_round = false;
  const int16_t stride = 480;
  #endif
  #ifdef PANEL_SQUARE_40_720
  const char *const board_name = "Adafruit Qualia ESP32-S3 RGB666: 4.0in 720x720 Square";
  const bool is_round = false;
  const int16_t stride = 720;
  #endif
  #ifdef PANEL_RECT_32_320_820
  const char *const board_name = "Adafruit Qualia ESP32-S3 RGB666: 3.2in 320x820 Rectangle";
  const bool is_round = false;
  const int16_t stride = 320;
  #endif
  #ifdef PANEL_RECT_37_240_960
  const char *const board_name = "Adafruit Qualia ESP32-S3 RGB666: 3.7in 240x960 Rectangle";
  const bool is_round = false;
  const int16_t stride = 240;
  #endif
  #ifdef PANEL_RECT_458_320_960
  const char *const board_name = "Adafruit Qualia ESP32-S3 RGB666: 4.58in 320x960 Rectangle";
  const bool is_round = false;
  const int16_t stride = 320;
  #endif

  namespace //anonymous namespace
  {
    Arduino_XCA9554SWSPI *expander = nullptr; // set in init_display(), used by set_backlight()
    Arduino_RGB_Display *gfx = nullptr; // set in init_display(), used by flush_rect()
  }

// adapted from https://github.com/adafruit/Adafruit_Learning_System_Guides/blob/main/Qualia/Qualia_S3_Product_Demo/Qualia_S3_Product_Demo.ino
// also this https://learn.adafruit.com/adafruit-qualia-esp32-s3-for-rgb666-displays/arduino-rainbow-demo
// SPDX-FileCopyrightText: 2023 Limor Fried for Adafruit Industries
// SPDX-License-Identifier: MIT

  Arduino_GFX *init_display()
  {
    expander = new Arduino_XCA9554SWSPI(
        PCA_TFT_RESET, PCA_TFT_CS, PCA_TFT_SCK, PCA_TFT_MOSI,
        &Wire, 0x3F);
    Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
        TFT_DE, TFT_VSYNC, TFT_HSYNC, TFT_PCLK,
        TFT_R1, TFT_R2, TFT_R3, TFT_R4, TFT_R5,
        TFT_G0, TFT_G1, TFT_G2, TFT_G3, TFT_G4, TFT_G5,
        TFT_B1, TFT_B2, TFT_B3, TFT_B4, TFT_B5,
        #if defined(PANEL_ROUND_40_720) // the 4" round displays have different pulse/sync values
        1 /* hsync_polarity */, 46 /* hsync_front_porch */, 2 /* hsync_pulse_width */, 44 /* hsync_back_porch */,
        1 /* vsync_polarity */, 50 /* vsync_front_porch */, 16 /* vsync_pulse_width */, 16 /* vsync_back_porch */
        #elif defined(PANEL_RECT_458_320_960)
        1 /* hsync_polarity */, 30 /* hsync_front_porch */, 10 /* hsync_pulse_width */, 50 /* hsync_back_porch */,
        1 /* vsync_polarity */, 15 /* vsync_front_porch */,  2 /* vsync_pulse_width */, 17 /* vsync_back_porch */
        #else 
        1 /* hsync_polarity */, 50 /* hsync_front_porch */, 2 /* hsync_pulse_width */, 44 /* hsync_back_porch */,
        1 /* vsync_polarity */, 16 /* vsync_front_porch */, 2 /* vsync_pulse_width */, 18 /* vsync_back_porch */
        #endif
      );
    
    gfx = new Arduino_RGB_Display(
    // 3.4" 480x480 square display
      #ifdef PANEL_SQUARE_34_480
      480 /* width */, 480 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
      expander, GFX_NOT_DEFINED /* RST */, tl034wvs05_b1477a_init_operations, sizeof(tl034wvs05_b1477a_init_operations)
      #endif
    // 4.0" 480x480 square 
      #ifdef PANEL_SQUARE_40_480
      480 /* width */, 480 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
      expander, GFX_NOT_DEFINED /* RST */, tl040wvs03_init_operations, sizeof(tl040wvs03_init_operations)
      #endif
    // 4.0" 720x720 square display
      #ifdef PANEL_SQUARE_40_720
      720 /* width */, 720 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
      expander, GFX_NOT_DEFINED /* RST */, NULL, 0
      #endif

// 3.2" 320x820 rectangle bar display
      #ifdef PANEL_RECT_32_320_820
      320 /* width */, 820 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
      expander, GFX_NOT_DEFINED /* RST */, tl032fwv01_init_operations, sizeof(tl032fwv01_init_operations)
      #endif
// 3.7" 240x960 rectangle bar display
      #ifdef PANEL_RECT_37_240_960
      240 /* width */, 960 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
      expander, GFX_NOT_DEFINED /* RST */, HD371001C40_init_operations, sizeof(HD371001C40_init_operations), 120 /* col_offset1 */
      #endif
// 4.58" 320x960 rectangle bar display
      #ifdef PANEL_RECT_458_320_960
      320 /* width */, 960 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
      expander, GFX_NOT_DEFINED /* RST */, HD458002C40_init_operations, sizeof(HD458002C40_init_operations), 80 /* col_offset1 */
      #endif
    // 2.1" round
      #ifdef PANEL_ROUND_21_480
      480 /* width */, 480 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
      expander, GFX_NOT_DEFINED /* RST */, TL021WVC02_init_operations, sizeof(TL021WVC02_init_operations)
      #endif
    // 2.8" 480x480 round display
      #ifdef PANEL_ROUND_28_480
      480 /* width */, 480 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
      expander, GFX_NOT_DEFINED /* RST */, TL028WVC01_init_operations, sizeof(TL028WVC01_init_operations)
      #endif
    // 4.0" 720x720 round display
      #ifdef PANEL_ROUND_40_720
      720 /* width */, 720 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
      expander, GFX_NOT_DEFINED /* RST */, hd40015c40_init_operations, sizeof(hd40015c40_init_operations)
      #endif
    );
    return gfx;
  }

  void set_backlight(uint8_t level)
  {
    if (expander){
      expander->pinMode(PCA_TFT_BACKLIGHT, OUTPUT);
      expander->digitalWrite(PCA_TFT_BACKLIGHT, level ? HIGH : LOW); //anything that isn't 0 is on
    }
  }

  void flush_rect(uint16_t *src, int16_t x, int16_t y, int16_t w, int16_t h, int16_t stride){
    flush_rect_rgb(src, gfx, x, y, w, h, stride);
  }
}
