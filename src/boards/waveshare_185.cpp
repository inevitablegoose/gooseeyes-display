#include "board.h"
#include "flush_helpers.h"
#include <Wire.h>
#include <driver/spi_master.h>
// https://docs.waveshare.com/ESP32-S3-LCD-1.85
// adapted from Waveshare's demo: https://github.com/waveshareteam/ESP32-S3-LCD-1.85
// (examples/esp-idf/ESP32-S3-LCD-1.85-Test/main/LCD_Driver)
//
// ST77916 360x360 round panel on QSPI. The panel's RESET is on a TCA9554 I/O expander (EXIO2).
// No PSRAM framebuffer: everything drawn goes straight over QSPI.
//
// Waveshare ships this board with two different ST77916 panels that need different init
// sequences. Their demo reads the panel ID (register 0x04) at boot and picks one; this does the
// same. To skip detection, build with -DWS185_PANEL_A or -DWS185_PANEL_B.
#if defined(WS185_PANEL_A) && defined(WS185_PANEL_B)
#error "Define at most one of WS185_PANEL_A / WS185_PANEL_B"
#endif

namespace board
{
  const char *const board_name = "Waveshare ESP32-S3-LCD-1.85";
  const bool is_round = true;
  const int16_t stride = 360;

  namespace
  { //anonymous namespace
    constexpr int8_t I2C_SDA = 11;
    constexpr int8_t I2C_SCL = 10;

    // TCA9554 expander
    constexpr uint8_t EXP_ADDR = 0x20;
    constexpr uint8_t EXP_REG_OUTPUT = 0x01;
    constexpr uint8_t EXP_REG_CONFIG = 0x03; // bit = 1 -> input
    constexpr uint8_t EXP_LCD_RST = 1;       // EXIO2

    constexpr int8_t LCD_CS = 21;
    constexpr int8_t LCD_SCK = 40;
    constexpr int8_t LCD_D0 = 46;
    constexpr int8_t LCD_D1 = 45;
    constexpr int8_t LCD_D2 = 42;
    constexpr int8_t LCD_D3 = 41;
    constexpr int8_t LCD_BACKLIGHT = 5;

    constexpr int32_t LCD_QSPI_HZ = 80000000; // Waveshare's demo runs it at 80 MHz

    constexpr uint32_t BACKLIGHT_PWM_HZ = 20000;
    constexpr uint8_t BACKLIGHT_PWM_BITS = 8; // level 0-255 maps straight to duty

    enum class PanelType
    {
      A, // ID 00 7F 7F 7F, or unrecognised: esp_lcd_st77916's default sequence (Waveshare's fallback)
      B, // ID 00 02 7F 7F: Waveshare's vendor_specific_init_new
    };

#if defined(WS185_PANEL_B)
    PanelType panel_type = PanelType::B;
#else
    PanelType panel_type = PanelType::A;
#endif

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

    // read-modify-write so the other expander pins (SD D3, IMU interrupts) are left alone
    void exp_set_pin(uint8_t bit, bool high)
    {
      uint8_t out = exp_read(EXP_REG_OUTPUT);
      out = high ? (out | (1 << bit)) : (out & ~(1 << bit));
      exp_write(EXP_REG_OUTPUT, out);
    }

    // Reads ST77916 register 0x04 the way Waveshare's demo does: single-line SPI at 3 MHz,
    // opcode 0x0B + 24-bit address (cmd << 8) on D0, then 4 bytes back on D1.
    // Runs before Arduino_ESP32QSPI claims the SPI host, so it sets the bus up and tears it down itself.
    bool read_panel_id(uint8_t id[4])
    {
      spi_bus_config_t buscfg = {};
      buscfg.mosi_io_num = LCD_D0;
      buscfg.miso_io_num = LCD_D1;
      buscfg.sclk_io_num = LCD_SCK;
      buscfg.quadwp_io_num = -1;
      buscfg.quadhd_io_num = -1;
      buscfg.max_transfer_sz = 64;
      if (spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_DISABLED) != ESP_OK)
      {
        return false;
      }

      spi_device_interface_config_t devcfg = {};
      devcfg.mode = 0;
      devcfg.clock_speed_hz = 3000000;
      devcfg.spics_io_num = -1; // CS driven by hand below
      devcfg.queue_size = 1;
      spi_device_handle_t dev = nullptr;
      bool ok = spi_bus_add_device(SPI2_HOST, &devcfg, &dev) == ESP_OK;

      if (ok)
      {
        uint8_t tx[8] = {0x0B, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00};
        uint8_t rx[8] = {};
        spi_transaction_t t = {};
        t.length = 8 * sizeof(tx);
        t.tx_buffer = tx;
        t.rx_buffer = rx;

        pinMode(LCD_CS, OUTPUT);
        digitalWrite(LCD_CS, LOW);
        ok = spi_device_polling_transmit(dev, &t) == ESP_OK;
        digitalWrite(LCD_CS, HIGH);
        memcpy(id, rx + 4, 4);
        spi_bus_remove_device(dev);
      }

      spi_bus_free(SPI2_HOST);
      return ok;
    }

    class Waveshare185Bus : public Arduino_ESP32QSPI
    {
    public:
      Waveshare185Bus() : Arduino_ESP32QSPI(LCD_CS, LCD_SCK, LCD_D0, LCD_D1, LCD_D2, LCD_D3) {}

      bool begin(int32_t speed = GFX_NOT_DEFINED, int8_t dataMode = GFX_NOT_DEFINED) override
      {
        Wire.begin(I2C_SDA, I2C_SCL);
        Wire.beginTransmission(EXP_ADDR);
        if (Wire.endTransmission() != 0)
        {
          return false; // expander not found
        }

        // latch RST high before making it an output so it never glitches low
        exp_write(EXP_REG_OUTPUT, exp_read(EXP_REG_OUTPUT) | (1 << EXP_LCD_RST));
        exp_write(EXP_REG_CONFIG, exp_read(EXP_REG_CONFIG) & ~(1 << EXP_LCD_RST));

        // hardware reset (timings from Waveshare's demo)
        exp_set_pin(EXP_LCD_RST, false);
        delay(10);
        exp_set_pin(EXP_LCD_RST, true);
        delay(50);

#if !defined(WS185_PANEL_A) && !defined(WS185_PANEL_B)
        uint8_t id[4];
        if (read_panel_id(id))
        {
          log_i("ST77916 ID: %02X %02X %02X %02X", id[0], id[1], id[2], id[3]);
          panel_type = (id[0] == 0x00 && id[1] == 0x02 && id[2] == 0x7F && id[3] == 0x7F) ? PanelType::B : PanelType::A;
        }
        else
        {
          log_w("ST77916 ID read failed, using panel A init");
        }
#endif

        return Arduino_ESP32QSPI::begin(speed == GFX_NOT_DEFINED ? LCD_QSPI_HZ : speed, dataMode);
      }
    };

    // Generated from Waveshare's demo tables, so they match it byte for byte:
    //   A = vendor_specific_init_default in their bundled esp_lcd_st77916.c
    //   B = vendor_specific_init_new in their ST77916.c
    // Both close to, but not the same as, Arduino_GFX's st77916_180 / st77916_150 presets.
    const uint8_t st77916_ws185_a_init_operations[] = {
        BEGIN_WRITE,
        WRITE_C8_D8, 0x36, 0x00, // MADCTL, sent first by esp_lcd_st77916
        WRITE_C8_D8, 0x3A, 0x55, // COLMOD RGB565, sent first by esp_lcd_st77916
        WRITE_C8_D8, 0xF0, 0x28,
        WRITE_C8_D8, 0xF2, 0x28,
        WRITE_C8_D8, 0x7C, 0xD1,
        WRITE_C8_D8, 0x83, 0xE0,
        WRITE_C8_D8, 0x84, 0x61,
        WRITE_C8_D8, 0xF2, 0x82,
        WRITE_C8_D8, 0xF0, 0x00,
        WRITE_C8_D8, 0xF0, 0x01,
        WRITE_C8_D8, 0xF1, 0x01,
        WRITE_C8_D8, 0xB0, 0x49,
        WRITE_C8_D8, 0xB1, 0x4A,
        WRITE_C8_D8, 0xB2, 0x1F,
        WRITE_C8_D8, 0xB4, 0x46,
        WRITE_C8_D8, 0xB5, 0x34,
        WRITE_C8_D8, 0xB6, 0xD5,
        WRITE_C8_D8, 0xB7, 0x30,
        WRITE_C8_D8, 0xB8, 0x04,
        WRITE_C8_D8, 0xBA, 0x00,
        WRITE_C8_D8, 0xBB, 0x08,
        WRITE_C8_D8, 0xBC, 0x08,
        WRITE_C8_D8, 0xBD, 0x00,
        WRITE_C8_D8, 0xC0, 0x80,
        WRITE_C8_D8, 0xC1, 0x10,
        WRITE_C8_D8, 0xC2, 0x37,
        WRITE_C8_D8, 0xC3, 0x80,
        WRITE_C8_D8, 0xC4, 0x10,
        WRITE_C8_D8, 0xC5, 0x37,
        WRITE_C8_D8, 0xC6, 0xA9,
        WRITE_C8_D8, 0xC7, 0x41,
        WRITE_C8_D8, 0xC8, 0x01,
        WRITE_C8_D8, 0xC9, 0xA9,
        WRITE_C8_D8, 0xCA, 0x41,
        WRITE_C8_D8, 0xCB, 0x01,
        WRITE_C8_D8, 0xD0, 0x91,
        WRITE_C8_D8, 0xD1, 0x68,
        WRITE_C8_D8, 0xD2, 0x68,
        WRITE_C8_D16, 0xF5, 0x00, 0xA5,
        WRITE_C8_D8, 0xF1, 0x10,
        WRITE_C8_D8, 0xF0, 0x00,
        WRITE_C8_D8, 0xF0, 0x02,
        WRITE_C8_BYTES, 0xE0, 14, 0x70, 0x09, 0x12, 0x0C, 0x0B, 0x27, 0x38, 0x54, 0x4E, 0x19, 0x15, 0x15, 0x2C, 0x2F,
        WRITE_C8_BYTES, 0xE1, 14, 0x70, 0x08, 0x11, 0x0C, 0x0B, 0x27, 0x38, 0x43, 0x4C, 0x18, 0x14, 0x14, 0x2B, 0x2D,
        WRITE_C8_D8, 0xF0, 0x10,
        WRITE_C8_D8, 0xF3, 0x10,
        WRITE_C8_D8, 0xE0, 0x08,
        WRITE_C8_D8, 0xE1, 0x00,
        WRITE_C8_D8, 0xE2, 0x0B,
        WRITE_C8_D8, 0xE3, 0x00,
        WRITE_C8_D8, 0xE4, 0xE0,
        WRITE_C8_D8, 0xE5, 0x06,
        WRITE_C8_D8, 0xE6, 0x21,
        WRITE_C8_D8, 0xE7, 0x00,
        WRITE_C8_D8, 0xE8, 0x05,
        WRITE_C8_D8, 0xE9, 0x82,
        WRITE_C8_D8, 0xEA, 0xDF,
        WRITE_C8_D8, 0xEB, 0x89,
        WRITE_C8_D8, 0xEC, 0x20,
        WRITE_C8_D8, 0xED, 0x14,
        WRITE_C8_D8, 0xEE, 0xFF,
        WRITE_C8_D8, 0xEF, 0x00,
        WRITE_C8_D8, 0xF8, 0xFF,
        WRITE_C8_D8, 0xF9, 0x00,
        WRITE_C8_D8, 0xFA, 0x00,
        WRITE_C8_D8, 0xFB, 0x30,
        WRITE_C8_D8, 0xFC, 0x00,
        WRITE_C8_D8, 0xFD, 0x00,
        WRITE_C8_D8, 0xFE, 0x00,
        WRITE_C8_D8, 0xFF, 0x00,
        WRITE_C8_D8, 0x60, 0x42,
        WRITE_C8_D8, 0x61, 0xE0,
        WRITE_C8_D8, 0x62, 0x40,
        WRITE_C8_D8, 0x63, 0x40,
        WRITE_C8_D8, 0x64, 0x02,
        WRITE_C8_D8, 0x65, 0x00,
        WRITE_C8_D8, 0x66, 0x40,
        WRITE_C8_D8, 0x67, 0x03,
        WRITE_C8_D8, 0x68, 0x00,
        WRITE_C8_D8, 0x69, 0x00,
        WRITE_C8_D8, 0x6A, 0x00,
        WRITE_C8_D8, 0x6B, 0x00,
        WRITE_C8_D8, 0x70, 0x42,
        WRITE_C8_D8, 0x71, 0xE0,
        WRITE_C8_D8, 0x72, 0x40,
        WRITE_C8_D8, 0x73, 0x40,
        WRITE_C8_D8, 0x74, 0x02,
        WRITE_C8_D8, 0x75, 0x00,
        WRITE_C8_D8, 0x76, 0x40,
        WRITE_C8_D8, 0x77, 0x03,
        WRITE_C8_D8, 0x78, 0x00,
        WRITE_C8_D8, 0x79, 0x00,
        WRITE_C8_D8, 0x7A, 0x00,
        WRITE_C8_D8, 0x7B, 0x00,
        WRITE_C8_D8, 0x80, 0x38,
        WRITE_C8_D8, 0x81, 0x00,
        WRITE_C8_D8, 0x82, 0x04,
        WRITE_C8_D8, 0x83, 0x02,
        WRITE_C8_D8, 0x84, 0xDC,
        WRITE_C8_D8, 0x85, 0x00,
        WRITE_C8_D8, 0x86, 0x00,
        WRITE_C8_D8, 0x87, 0x00,
        WRITE_C8_D8, 0x88, 0x38,
        WRITE_C8_D8, 0x89, 0x00,
        WRITE_C8_D8, 0x8A, 0x06,
        WRITE_C8_D8, 0x8B, 0x02,
        WRITE_C8_D8, 0x8C, 0xDE,
        WRITE_C8_D8, 0x8D, 0x00,
        WRITE_C8_D8, 0x8E, 0x00,
        WRITE_C8_D8, 0x8F, 0x00,
        WRITE_C8_D8, 0x90, 0x38,
        WRITE_C8_D8, 0x91, 0x00,
        WRITE_C8_D8, 0x92, 0x08,
        WRITE_C8_D8, 0x93, 0x02,
        WRITE_C8_D8, 0x94, 0xE0,
        WRITE_C8_D8, 0x95, 0x00,
        WRITE_C8_D8, 0x96, 0x00,
        WRITE_C8_D8, 0x97, 0x00,
        WRITE_C8_D8, 0x98, 0x38,
        WRITE_C8_D8, 0x99, 0x00,
        WRITE_C8_D8, 0x9A, 0x0A,
        WRITE_C8_D8, 0x9B, 0x02,
        WRITE_C8_D8, 0x9C, 0xE2,
        WRITE_C8_D8, 0x9D, 0x00,
        WRITE_C8_D8, 0x9E, 0x00,
        WRITE_C8_D8, 0x9F, 0x00,
        WRITE_C8_D8, 0xA0, 0x38,
        WRITE_C8_D8, 0xA1, 0x00,
        WRITE_C8_D8, 0xA2, 0x03,
        WRITE_C8_D8, 0xA3, 0x02,
        WRITE_C8_D8, 0xA4, 0xDB,
        WRITE_C8_D8, 0xA5, 0x00,
        WRITE_C8_D8, 0xA6, 0x00,
        WRITE_C8_D8, 0xA7, 0x00,
        WRITE_C8_D8, 0xA8, 0x38,
        WRITE_C8_D8, 0xA9, 0x00,
        WRITE_C8_D8, 0xAA, 0x05,
        WRITE_C8_D8, 0xAB, 0x02,
        WRITE_C8_D8, 0xAC, 0xDD,
        WRITE_C8_D8, 0xAD, 0x00,
        WRITE_C8_D8, 0xAE, 0x00,
        WRITE_C8_D8, 0xAF, 0x00,
        WRITE_C8_D8, 0xB0, 0x38,
        WRITE_C8_D8, 0xB1, 0x00,
        WRITE_C8_D8, 0xB2, 0x07,
        WRITE_C8_D8, 0xB3, 0x02,
        WRITE_C8_D8, 0xB4, 0xDF,
        WRITE_C8_D8, 0xB5, 0x00,
        WRITE_C8_D8, 0xB6, 0x00,
        WRITE_C8_D8, 0xB7, 0x00,
        WRITE_C8_D8, 0xB8, 0x38,
        WRITE_C8_D8, 0xB9, 0x00,
        WRITE_C8_D8, 0xBA, 0x09,
        WRITE_C8_D8, 0xBB, 0x02,
        WRITE_C8_D8, 0xBC, 0xE1,
        WRITE_C8_D8, 0xBD, 0x00,
        WRITE_C8_D8, 0xBE, 0x00,
        WRITE_C8_D8, 0xBF, 0x00,
        WRITE_C8_D8, 0xC0, 0x22,
        WRITE_C8_D8, 0xC1, 0xAA,
        WRITE_C8_D8, 0xC2, 0x65,
        WRITE_C8_D8, 0xC3, 0x74,
        WRITE_C8_D8, 0xC4, 0x47,
        WRITE_C8_D8, 0xC5, 0x56,
        WRITE_C8_D8, 0xC6, 0x00,
        WRITE_C8_D8, 0xC7, 0x88,
        WRITE_C8_D8, 0xC8, 0x99,
        WRITE_C8_D8, 0xC9, 0x33,
        WRITE_C8_D8, 0xD0, 0x11,
        WRITE_C8_D8, 0xD1, 0xAA,
        WRITE_C8_D8, 0xD2, 0x65,
        WRITE_C8_D8, 0xD3, 0x74,
        WRITE_C8_D8, 0xD4, 0x47,
        WRITE_C8_D8, 0xD5, 0x56,
        WRITE_C8_D8, 0xD6, 0x00,
        WRITE_C8_D8, 0xD7, 0x88,
        WRITE_C8_D8, 0xD8, 0x99,
        WRITE_C8_D8, 0xD9, 0x33,
        WRITE_C8_D8, 0xF3, 0x01,
        WRITE_C8_D8, 0xF0, 0x00,
        WRITE_COMMAND_8, 0x21,
        WRITE_COMMAND_8, 0x11,
        END_WRITE,
        DELAY, 120,
        BEGIN_WRITE,
        WRITE_COMMAND_8, 0x29,
        END_WRITE};

    const uint8_t st77916_ws185_b_init_operations[] = {
        BEGIN_WRITE,
        WRITE_C8_D8, 0x36, 0x00, // MADCTL, sent first by esp_lcd_st77916
        WRITE_C8_D8, 0x3A, 0x55, // COLMOD RGB565, sent first by esp_lcd_st77916
        WRITE_C8_D8, 0xF0, 0x28,
        WRITE_C8_D8, 0xF2, 0x28,
        WRITE_C8_D8, 0x73, 0xF0,
        WRITE_C8_D8, 0x7C, 0xD1,
        WRITE_C8_D8, 0x83, 0xE0,
        WRITE_C8_D8, 0x84, 0x61,
        WRITE_C8_D8, 0xF2, 0x82,
        WRITE_C8_D8, 0xF0, 0x00,
        WRITE_C8_D8, 0xF0, 0x01,
        WRITE_C8_D8, 0xF1, 0x01,
        WRITE_C8_D8, 0xB0, 0x56,
        WRITE_C8_D8, 0xB1, 0x4D,
        WRITE_C8_D8, 0xB2, 0x24,
        WRITE_C8_D8, 0xB4, 0x87,
        WRITE_C8_D8, 0xB5, 0x44,
        WRITE_C8_D8, 0xB6, 0x8B,
        WRITE_C8_D8, 0xB7, 0x40,
        WRITE_C8_D8, 0xB8, 0x86,
        WRITE_C8_D8, 0xBA, 0x00,
        WRITE_C8_D8, 0xBB, 0x08,
        WRITE_C8_D8, 0xBC, 0x08,
        WRITE_C8_D8, 0xBD, 0x00,
        WRITE_C8_D8, 0xC0, 0x80,
        WRITE_C8_D8, 0xC1, 0x10,
        WRITE_C8_D8, 0xC2, 0x37,
        WRITE_C8_D8, 0xC3, 0x80,
        WRITE_C8_D8, 0xC4, 0x10,
        WRITE_C8_D8, 0xC5, 0x37,
        WRITE_C8_D8, 0xC6, 0xA9,
        WRITE_C8_D8, 0xC7, 0x41,
        WRITE_C8_D8, 0xC8, 0x01,
        WRITE_C8_D8, 0xC9, 0xA9,
        WRITE_C8_D8, 0xCA, 0x41,
        WRITE_C8_D8, 0xCB, 0x01,
        WRITE_C8_D8, 0xD0, 0x91,
        WRITE_C8_D8, 0xD1, 0x68,
        WRITE_C8_D8, 0xD2, 0x68,
        WRITE_C8_D16, 0xF5, 0x00, 0xA5,
        WRITE_C8_D8, 0xDD, 0x4F,
        WRITE_C8_D8, 0xDE, 0x4F,
        WRITE_C8_D8, 0xF1, 0x10,
        WRITE_C8_D8, 0xF0, 0x00,
        WRITE_C8_D8, 0xF0, 0x02,
        WRITE_C8_BYTES, 0xE0, 14, 0xF0, 0x0A, 0x10, 0x09, 0x09, 0x36, 0x35, 0x33, 0x4A, 0x29, 0x15, 0x15, 0x2E, 0x34,
        WRITE_C8_BYTES, 0xE1, 14, 0xF0, 0x0A, 0x0F, 0x08, 0x08, 0x05, 0x34, 0x33, 0x4A, 0x39, 0x15, 0x15, 0x2D, 0x33,
        WRITE_C8_D8, 0xF0, 0x10,
        WRITE_C8_D8, 0xF3, 0x10,
        WRITE_C8_D8, 0xE0, 0x07,
        WRITE_C8_D8, 0xE1, 0x00,
        WRITE_C8_D8, 0xE2, 0x00,
        WRITE_C8_D8, 0xE3, 0x00,
        WRITE_C8_D8, 0xE4, 0xE0,
        WRITE_C8_D8, 0xE5, 0x06,
        WRITE_C8_D8, 0xE6, 0x21,
        WRITE_C8_D8, 0xE7, 0x01,
        WRITE_C8_D8, 0xE8, 0x05,
        WRITE_C8_D8, 0xE9, 0x02,
        WRITE_C8_D8, 0xEA, 0xDA,
        WRITE_C8_D8, 0xEB, 0x00,
        WRITE_C8_D8, 0xEC, 0x00,
        WRITE_C8_D8, 0xED, 0x0F,
        WRITE_C8_D8, 0xEE, 0x00,
        WRITE_C8_D8, 0xEF, 0x00,
        WRITE_C8_D8, 0xF8, 0x00,
        WRITE_C8_D8, 0xF9, 0x00,
        WRITE_C8_D8, 0xFA, 0x00,
        WRITE_C8_D8, 0xFB, 0x00,
        WRITE_C8_D8, 0xFC, 0x00,
        WRITE_C8_D8, 0xFD, 0x00,
        WRITE_C8_D8, 0xFE, 0x00,
        WRITE_C8_D8, 0xFF, 0x00,
        WRITE_C8_D8, 0x60, 0x40,
        WRITE_C8_D8, 0x61, 0x04,
        WRITE_C8_D8, 0x62, 0x00,
        WRITE_C8_D8, 0x63, 0x42,
        WRITE_C8_D8, 0x64, 0xD9,
        WRITE_C8_D8, 0x65, 0x00,
        WRITE_C8_D8, 0x66, 0x00,
        WRITE_C8_D8, 0x67, 0x00,
        WRITE_C8_D8, 0x68, 0x00,
        WRITE_C8_D8, 0x69, 0x00,
        WRITE_C8_D8, 0x6A, 0x00,
        WRITE_C8_D8, 0x6B, 0x00,
        WRITE_C8_D8, 0x70, 0x40,
        WRITE_C8_D8, 0x71, 0x03,
        WRITE_C8_D8, 0x72, 0x00,
        WRITE_C8_D8, 0x73, 0x42,
        WRITE_C8_D8, 0x74, 0xD8,
        WRITE_C8_D8, 0x75, 0x00,
        WRITE_C8_D8, 0x76, 0x00,
        WRITE_C8_D8, 0x77, 0x00,
        WRITE_C8_D8, 0x78, 0x00,
        WRITE_C8_D8, 0x79, 0x00,
        WRITE_C8_D8, 0x7A, 0x00,
        WRITE_C8_D8, 0x7B, 0x00,
        WRITE_C8_D8, 0x80, 0x48,
        WRITE_C8_D8, 0x81, 0x00,
        WRITE_C8_D8, 0x82, 0x06,
        WRITE_C8_D8, 0x83, 0x02,
        WRITE_C8_D8, 0x84, 0xD6,
        WRITE_C8_D8, 0x85, 0x04,
        WRITE_C8_D8, 0x86, 0x00,
        WRITE_C8_D8, 0x87, 0x00,
        WRITE_C8_D8, 0x88, 0x48,
        WRITE_C8_D8, 0x89, 0x00,
        WRITE_C8_D8, 0x8A, 0x08,
        WRITE_C8_D8, 0x8B, 0x02,
        WRITE_C8_D8, 0x8C, 0xD8,
        WRITE_C8_D8, 0x8D, 0x04,
        WRITE_C8_D8, 0x8E, 0x00,
        WRITE_C8_D8, 0x8F, 0x00,
        WRITE_C8_D8, 0x90, 0x48,
        WRITE_C8_D8, 0x91, 0x00,
        WRITE_C8_D8, 0x92, 0x0A,
        WRITE_C8_D8, 0x93, 0x02,
        WRITE_C8_D8, 0x94, 0xDA,
        WRITE_C8_D8, 0x95, 0x04,
        WRITE_C8_D8, 0x96, 0x00,
        WRITE_C8_D8, 0x97, 0x00,
        WRITE_C8_D8, 0x98, 0x48,
        WRITE_C8_D8, 0x99, 0x00,
        WRITE_C8_D8, 0x9A, 0x0C,
        WRITE_C8_D8, 0x9B, 0x02,
        WRITE_C8_D8, 0x9C, 0xDC,
        WRITE_C8_D8, 0x9D, 0x04,
        WRITE_C8_D8, 0x9E, 0x00,
        WRITE_C8_D8, 0x9F, 0x00,
        WRITE_C8_D8, 0xA0, 0x48,
        WRITE_C8_D8, 0xA1, 0x00,
        WRITE_C8_D8, 0xA2, 0x05,
        WRITE_C8_D8, 0xA3, 0x02,
        WRITE_C8_D8, 0xA4, 0xD5,
        WRITE_C8_D8, 0xA5, 0x04,
        WRITE_C8_D8, 0xA6, 0x00,
        WRITE_C8_D8, 0xA7, 0x00,
        WRITE_C8_D8, 0xA8, 0x48,
        WRITE_C8_D8, 0xA9, 0x00,
        WRITE_C8_D8, 0xAA, 0x07,
        WRITE_C8_D8, 0xAB, 0x02,
        WRITE_C8_D8, 0xAC, 0xD7,
        WRITE_C8_D8, 0xAD, 0x04,
        WRITE_C8_D8, 0xAE, 0x00,
        WRITE_C8_D8, 0xAF, 0x00,
        WRITE_C8_D8, 0xB0, 0x48,
        WRITE_C8_D8, 0xB1, 0x00,
        WRITE_C8_D8, 0xB2, 0x09,
        WRITE_C8_D8, 0xB3, 0x02,
        WRITE_C8_D8, 0xB4, 0xD9,
        WRITE_C8_D8, 0xB5, 0x04,
        WRITE_C8_D8, 0xB6, 0x00,
        WRITE_C8_D8, 0xB7, 0x00,
        WRITE_C8_D8, 0xB8, 0x48,
        WRITE_C8_D8, 0xB9, 0x00,
        WRITE_C8_D8, 0xBA, 0x0B,
        WRITE_C8_D8, 0xBB, 0x02,
        WRITE_C8_D8, 0xBC, 0xDB,
        WRITE_C8_D8, 0xBD, 0x04,
        WRITE_C8_D8, 0xBE, 0x00,
        WRITE_C8_D8, 0xBF, 0x00,
        WRITE_C8_D8, 0xC0, 0x10,
        WRITE_C8_D8, 0xC1, 0x47,
        WRITE_C8_D8, 0xC2, 0x56,
        WRITE_C8_D8, 0xC3, 0x65,
        WRITE_C8_D8, 0xC4, 0x74,
        WRITE_C8_D8, 0xC5, 0x88,
        WRITE_C8_D8, 0xC6, 0x99,
        WRITE_C8_D8, 0xC7, 0x01,
        WRITE_C8_D8, 0xC8, 0xBB,
        WRITE_C8_D8, 0xC9, 0xAA,
        WRITE_C8_D8, 0xD0, 0x10,
        WRITE_C8_D8, 0xD1, 0x47,
        WRITE_C8_D8, 0xD2, 0x56,
        WRITE_C8_D8, 0xD3, 0x65,
        WRITE_C8_D8, 0xD4, 0x74,
        WRITE_C8_D8, 0xD5, 0x88,
        WRITE_C8_D8, 0xD6, 0x99,
        WRITE_C8_D8, 0xD7, 0x01,
        WRITE_C8_D8, 0xD8, 0xBB,
        WRITE_C8_D8, 0xD9, 0xAA,
        WRITE_C8_D8, 0xF3, 0x01,
        WRITE_C8_D8, 0xF0, 0x00,
        WRITE_C8_D8, 0x21, 0x00,
        WRITE_C8_D8, 0x11, 0x00,
        END_WRITE,
        DELAY, 120,
        BEGIN_WRITE,
        WRITE_C8_D8, 0x29, 0x00,
        END_WRITE};

    // Arduino_ST77916 keeps its init table private, so pick the table here instead
    class Waveshare185Display : public Arduino_ST77916
    {
    public:
      Waveshare185Display(Arduino_DataBus *bus)
          // ips = true: both tables end with INVON, and tftInit's invertDisplay(false) must keep it on
          : Arduino_ST77916(bus, GFX_NOT_DEFINED /* RST: on expander, done in Waveshare185Bus */, 0 /* rotation */,
                            true /* ips */, 360 /* width */, 360 /* height */) {}

    protected:
      void tftInit() override
      {
        _bus->sendCommand(ST77916_SWRESET);
        delay(ST77916_RST_DELAY);

        if (panel_type == PanelType::B)
        {
          _bus->batchOperation(st77916_ws185_b_init_operations, sizeof(st77916_ws185_b_init_operations));
        }
        else
        {
          _bus->batchOperation(st77916_ws185_a_init_operations, sizeof(st77916_ws185_a_init_operations));
        }

        invertDisplay(false);
      }
    };

    bool backlight_attached = false;
    Waveshare185Display *tft = nullptr; // set in init_display(), used by flush_rect()
  }

  Arduino_GFX *init_display()
  {
    tft = new Waveshare185Display(new Waveshare185Bus());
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
