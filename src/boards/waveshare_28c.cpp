#include "board.h"
#include "flush_helpers.h"
#include <Wire.h>
// https://docs.waveshare.com/ESP32-S3-LCD-2.8C
// adapted from https://github.com/stefankn/esp32-s3-lcd-2.8c-template (Waveshare's demo driver)
// and https://github.com/Pithone/RoundDemoDisplayUI480p
//
// ST7701S 480x480 round panel on a 16-bit RGB bus. The panel's 3-wire SPI command bus
// is bit-banged on GPIO 1/2, but its CS and RESET live on a TCA9554 I/O expander, so
// Arduino_GFX's stock buses don't fit: WaveshareBus below is Arduino_SWSPI with CS and
// reset routed through the expander.
namespace board
{
  const char *const board_name = "Waveshare ESP32-S3-LCD-2.8C";
  const bool is_round = true;
  const int16_t stride = 480;

  namespace
  { //anonymous namespace
    constexpr int8_t I2C_SDA = 15;
    constexpr int8_t I2C_SCL = 7;

    // TCA9554 expander
    constexpr uint8_t EXP_ADDR = 0x20;
    constexpr uint8_t EXP_REG_OUTPUT = 0x01;
    constexpr uint8_t EXP_REG_CONFIG = 0x03; // bit = 1 -> input
    constexpr uint8_t EXP_LCD_RST = 0;       // EXIO1
    constexpr uint8_t EXP_LCD_CS = 2;        // EXIO3

    // panel command bus (3-wire / 9-bit SPI). shared with the SD card's CMD/CLK.
    constexpr int8_t LCD_SCK = 2;
    constexpr int8_t LCD_MOSI = 1;

    constexpr int8_t LCD_BACKLIGHT = 6;
    constexpr uint32_t BACKLIGHT_PWM_HZ = 20000;
    constexpr uint8_t BACKLIGHT_PWM_BITS = 8; // level 0-255 maps straight to duty

    uint8_t exp_read(uint8_t reg)
    {
      Wire.beginTransmission(EXP_ADDR);
      Wire.write(reg);
      if (Wire.endTransmission(false) != 0 || Wire.requestFrom(EXP_ADDR, (uint8_t)1) != 1)
      {
        return 0xFF;
      }
      return Wire.read();
    }

    void exp_write(uint8_t reg, uint8_t value)
    {
      Wire.beginTransmission(EXP_ADDR);
      Wire.write(reg);
      Wire.write(value);
      Wire.endTransmission();
    }

    // read-modify-write so other users of the expander (touch reset, SD D3, buzzer) are left alone
    void exp_set_pin(uint8_t bit, bool high)
    {
      uint8_t out = exp_read(EXP_REG_OUTPUT);
      out = high ? (out | (1 << bit)) : (out & ~(1 << bit));
      exp_write(EXP_REG_OUTPUT, out);
    }

    class WaveshareBus : public Arduino_SWSPI
    {
    public:
      WaveshareBus() : Arduino_SWSPI(GFX_NOT_DEFINED /* DC: 9-bit mode */, GFX_NOT_DEFINED /* CS: on expander */,
                                     LCD_SCK, LCD_MOSI) {}

      bool begin(int32_t speed = GFX_NOT_DEFINED, int8_t dataMode = GFX_NOT_DEFINED) override
      {
        Wire.begin(I2C_SDA, I2C_SCL);
        Wire.beginTransmission(EXP_ADDR);
        if (Wire.endTransmission() != 0)
        {
          return false; // expander not found
        }

        // drive the output latch high (CS deselected, RST released) before making the pins outputs,
        // so they never glitch low
        exp_write(EXP_REG_OUTPUT, exp_read(EXP_REG_OUTPUT) | (1 << EXP_LCD_RST) | (1 << EXP_LCD_CS));
        exp_write(EXP_REG_CONFIG, exp_read(EXP_REG_CONFIG) & ~((1 << EXP_LCD_RST) | (1 << EXP_LCD_CS)));

        // hardware reset
        exp_set_pin(EXP_LCD_RST, false);
        delay(20);
        exp_set_pin(EXP_LCD_RST, true);
        delay(120);

        return Arduino_SWSPI::begin(speed, dataMode);
      }

      void beginWrite() override
      {
        Arduino_SWSPI::beginWrite();
        exp_set_pin(EXP_LCD_CS, false);
      }

      void endWrite() override
      {
        exp_set_pin(EXP_LCD_CS, true);
        Arduino_SWSPI::endWrite();
      }
    };

    // Waveshare's ST7701 sequence. Identical to Arduino_GFX's TL028WVC01_init_operations
    // except B1 (VCOM) = 0x3E instead of 0x2D.
    const uint8_t waveshare_28c_init_operations[] = {
        BEGIN_WRITE,

        WRITE_COMMAND_8, 0xFF,
        WRITE_BYTES, 5,
        0x77, 0x01, 0x00, 0x00, 0x13,
        WRITE_C8_D8, 0xEF, 0x08,

        WRITE_COMMAND_8, 0xFF,
        WRITE_BYTES, 5,
        0x77, 0x01, 0x00, 0x00, 0x10,

        WRITE_C8_D16, 0xC0, 0x3B, 0x00,
        WRITE_C8_D16, 0xC1, 0x10, 0x0C,
        WRITE_C8_D16, 0xC2, 0x07, 0x0A,
        WRITE_C8_D8, 0xC7, 0x00,
        WRITE_C8_D8, 0xCC, 0x10,
        WRITE_C8_D8, 0xCD, 0x08,

        WRITE_COMMAND_8, 0xB0,
        WRITE_BYTES, 16,
        0x05, 0x12, 0x98, 0x0E, 0x0F, 0x07, 0x07, 0x09, 0x09, 0x23, 0x05, 0x52, 0x0F, 0x67, 0x2C, 0x11,

        WRITE_COMMAND_8, 0xB1,
        WRITE_BYTES, 16,
        0x0B, 0x11, 0x97, 0x0C, 0x12, 0x06, 0x06, 0x08, 0x08, 0x22, 0x03, 0x51, 0x11, 0x66, 0x2B, 0x0F,

        WRITE_COMMAND_8, 0xFF,
        WRITE_BYTES, 5,
        0x77, 0x01, 0x00, 0x00, 0x11,

        WRITE_C8_D8, 0xB0, 0x5D,
        WRITE_C8_D8, 0xB1, 0x3E,
        WRITE_C8_D8, 0xB2, 0x81,
        WRITE_C8_D8, 0xB3, 0x80,
        WRITE_C8_D8, 0xB5, 0x4E,
        WRITE_C8_D8, 0xB7, 0x85,
        WRITE_C8_D8, 0xB8, 0x20,
        WRITE_C8_D8, 0xC1, 0x78,
        WRITE_C8_D8, 0xC2, 0x78,
        WRITE_C8_D8, 0xD0, 0x88,

        WRITE_COMMAND_8, 0xE0,
        WRITE_BYTES, 3,
        0x00, 0x00, 0x02,

        WRITE_COMMAND_8, 0xE1,
        WRITE_BYTES, 11,
        0x06, 0x30, 0x08, 0x30, 0x05, 0x30, 0x07, 0x30, 0x00, 0x33, 0x33,

        WRITE_COMMAND_8, 0xE2,
        WRITE_BYTES, 12,
        0x11, 0x11, 0x33, 0x33, 0xF4, 0x00, 0x00, 0x00, 0xF4, 0x00, 0x00, 0x00,

        WRITE_COMMAND_8, 0xE3,
        WRITE_BYTES, 4,
        0x00, 0x00, 0x11, 0x11,

        WRITE_C8_D16, 0xE4, 0x44, 0x44,

        WRITE_COMMAND_8, 0xE5,
        WRITE_BYTES, 16,
        0x0D, 0xF5, 0x30, 0xF0, 0x0F, 0xF7, 0x30, 0xF0, 0x09, 0xF1, 0x30, 0xF0, 0x0B, 0xF3, 0x30, 0xF0,

        WRITE_COMMAND_8, 0xE6,
        WRITE_BYTES, 4,
        0x00, 0x00, 0x11, 0x11,

        WRITE_C8_D16, 0xE7, 0x44, 0x44,

        WRITE_COMMAND_8, 0xE8,
        WRITE_BYTES, 16,
        0x0C, 0xF4, 0x30, 0xF0, 0x0E, 0xF6, 0x30, 0xF0, 0x08, 0xF0, 0x30, 0xF0, 0x0A, 0xF2, 0x30, 0xF0,

        WRITE_C8_D16, 0xE9, 0x36, 0x01,

        WRITE_COMMAND_8, 0xEB,
        WRITE_BYTES, 7,
        0x00, 0x01, 0xE4, 0xE4, 0x44, 0x88, 0x40,

        WRITE_COMMAND_8, 0xED,
        WRITE_BYTES, 16,
        0xFF, 0x10, 0xAF, 0x76, 0x54, 0x2B, 0xCF, 0xFF, 0xFF, 0xFC, 0xB2, 0x45, 0x67, 0xFA, 0x01, 0xFF,

        WRITE_COMMAND_8, 0xEF,
        WRITE_BYTES, 6,
        0x08, 0x08, 0x08, 0x45, 0x3F, 0x54,

        WRITE_COMMAND_8, 0xFF,
        WRITE_BYTES, 5,
        0x77, 0x01, 0x00, 0x00, 0x00,

        WRITE_COMMAND_8, 0x11, // sleep out

        END_WRITE,
        DELAY, 120,
        BEGIN_WRITE,

        WRITE_C8_D8, 0x3A, 0x66, // RGB666 interface
        WRITE_C8_D8, 0x36, 0x00,
        WRITE_C8_D8, 0x35, 0x00,

        WRITE_COMMAND_8, 0x29, // display on
        END_WRITE,
        DELAY, 50};

    bool backlight_attached = false;
    Arduino_RGB_Display *gfx = nullptr; // set in init_display(), used by flush_rect()
  }

  Arduino_GFX *init_display()
  {
    Arduino_DataBus *bus = new WaveshareBus();

    Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
        40 /* DE */, 39 /* VSYNC */, 38 /* HSYNC */, 41 /* PCLK */,
        46 /* R0 */, 3 /* R1 */, 8 /* R2 */, 18 /* R3 */, 17 /* R4 */,
        14 /* G0 */, 13 /* G1 */, 12 /* G2 */, 11 /* G3 */, 10 /* G4 */, 9 /* G5 */,
        5 /* B0 */, 45 /* B1 */, 48 /* B2 */, 47 /* B3 */, 21 /* B4 */,
        1 /* hsync_polarity */, 50 /* hsync_front_porch */, 8 /* hsync_pulse_width */, 10 /* hsync_back_porch */,
        1 /* vsync_polarity */, 8 /* vsync_front_porch */, 2 /* vsync_pulse_width */, 18 /* vsync_back_porch */,
        0 /* pclk_active_neg */, 18000000 /* prefer_speed */, false /* useBigEndian */,
        0 /* de_idle_high */, 0 /* pclk_idle_high */, 480 * 10 /* bounce_buffer_size_px */);

    gfx = new Arduino_RGB_Display(
        480 /* width */, 480 /* height */, rgbpanel, 0 /* rotation */, auto_flush /* auto_flush */,
        bus, GFX_NOT_DEFINED /* RST: handled by WaveshareBus */,
        waveshare_28c_init_operations, sizeof(waveshare_28c_init_operations));
    return gfx;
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
    flush_rect_rgb(src, gfx, x, y, w, h, stride);
  }
}
