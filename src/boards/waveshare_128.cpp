#include "board.h"
#include "flush_helpers.h"
// https://docs.waveshare.com/ESP32-S3-LCD-1.28
// pins from Waveshare's demo: https://github.com/waveshareteam/ESP32-S3-LCD-1.28 (DEV_Config.h)
//
// GC9A01A 240x240 round panel on plain 4-wire SPI. Arduino_GFX's built-in GC9A01 init sequence
// matches Waveshare's apart from MADCTL (sent by setRotation) and INVON (sent because ips = true).
// No PSRAM framebuffer: everything drawn goes straight over SPI.
namespace board
{
  const char *const board_name = "Waveshare ESP32-S3-LCD-1.28";
  const bool is_round = true;
  const int16_t stride = 240;

  namespace
  { //anonymous namespace
    constexpr int8_t LCD_DC = 8;
    constexpr int8_t LCD_CS = 9;
    constexpr int8_t LCD_SCK = 10;
    constexpr int8_t LCD_MOSI = 11;
    constexpr int8_t LCD_RST = 12;
    constexpr int8_t LCD_BACKLIGHT = 40;

    constexpr int32_t LCD_SPI_HZ = 80000000; // Waveshare's TFT_eSPI setup runs it at 80 MHz

    constexpr uint32_t BACKLIGHT_PWM_HZ = 20000;
    constexpr uint8_t BACKLIGHT_PWM_BITS = 8; // level 0-255 maps straight to duty

    // only here to make 80 MHz the default when gfx->begin() is called without a speed
    class Waveshare128Bus : public Arduino_ESP32SPI
    {
    public:
      Waveshare128Bus() : Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI, GFX_NOT_DEFINED /* MISO */) {}

      bool begin(int32_t speed = GFX_NOT_DEFINED, int8_t dataMode = GFX_NOT_DEFINED) override
      {
        return Arduino_ESP32SPI::begin(speed == GFX_NOT_DEFINED ? LCD_SPI_HZ : speed, dataMode);
      }
    };

    bool backlight_attached = false;
    Arduino_GC9A01 *tft = nullptr; // set in init_display(), used by flush_rect()
  }

  Arduino_GFX *init_display()
  {
    Arduino_DataBus *bus = new Waveshare128Bus();
    tft = new Arduino_GC9A01(bus, LCD_RST, 0 /* rotation */, true /* ips */, 240 /* width */, 240 /* height */);
    return tft;
  }

  void set_backlight(uint8_t level)
  {
    if (!backlight_attached)
    {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
      ledcAttach(LCD_BACKLIGHT, BACKLIGHT_PWM_HZ, BACKLIGHT_PWM_BITS);
#else
      ledcSetup(0, BACKLIGHT_PWM_HZ, BACKLIGHT_PWM_BITS);
      ledcAttachPin(LCD_BACKLIGHT, 0);
#endif
      backlight_attached = true;
    }
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(LCD_BACKLIGHT, level);
#else
    ledcWrite(0, level);
#endif
  }
  void flush_rect(uint16_t *src, int16_t x, int16_t y, int16_t w, int16_t h, int16_t stride){
    flush_rect_tft(src, tft, x, y, w, h, stride);
  }
}
