/*
  PDQgraphicstest, ported from Arduino_GFX's examples/PDQgraphicstest to use board::init_display().
  https://github.com/moononournation/Arduino_GFX/tree/master/examples/PDQgraphicstest

  Adapted from the Adafruit and Xark's PDQ graphicstest sketch.
  See end of file for original header text and MIT license info.

  Build with one of the *_pdq environments, e.g. `pio run -e waveshare_128_pdq -t upload -t monitor`.
  Results are printed to serial and drawn on screen; the run repeats every minute.
*/
#include <Arduino.h>
#include "../boards/board.h"

static Arduino_GFX *gfx = nullptr;

static int32_t w, h, n, n1, cx, cy, cx1, cy1, cn, cn1;
static uint8_t tsa, tsb, tsc, ds;

static void serialOut(const char *item, int32_t v, uint32_t d, bool clear);
static void printnice(const char *item, long int v);
static int32_t testFillScreen();
static int32_t testText();
static int32_t testPixels();
static int32_t testLines();
static int32_t testFastLines();
static int32_t testFilledRects();
static int32_t testRects();
static int32_t testFilledCircles(uint8_t radius);
static int32_t testCircles(uint8_t radius);
static int32_t testFillArcs();
static int32_t testArcs();
static int32_t testFilledTriangles();
static int32_t testTriangles();
static int32_t testFilledRoundRects();
static int32_t testRoundRects();

void setup()
{
  Serial.begin(115200);
  // while (!Serial);
  Serial.println("Arduino_GFX PDQgraphicstest");
  Serial.printf("Board: %s (%s)\n", board::board_name, board::is_round ? "round" : "not round");

  gfx = board::init_display();
  if (!gfx)
  {
    Serial.println("board::init_display() returned null!");
    while (true)
    {
      delay(1000);
    }
  }
  if (!gfx->begin())
  {
    Serial.println("gfx->begin() failed!");
  }
  board::set_backlight(255);

  w = gfx->width();
  h = gfx->height();
  n = min(w, h);
  n1 = n - 1;
  cx = w / 2;
  cy = h / 2;
  cx1 = cx - 1;
  cy1 = cy - 1;
  cn = min(cx1, cy1);
  cn1 = cn - 1;
  tsa = ((w <= 176) || (h <= 160)) ? 1 : (((w <= 240) || (h <= 240)) ? 2 : 3); // text size A
  tsb = ((w <= 272) || (h <= 220)) ? 1 : 2;                                    // text size B
  tsc = ((w <= 220) || (h <= 220)) ? 1 : 2;                                    // text size C
  ds = (w <= 160) ? 9 : ((w <= 280) ? 10 : 12);                                // digit size
  Serial.printf("Display: %ldx%ld\n", (long)w, (long)h);
}

static inline uint32_t micros_start() __attribute__((always_inline));
static inline uint32_t micros_start()
{
  uint8_t oms = millis();
  while ((uint8_t)millis() == oms)
    ;
  return micros();
}

void loop(void)
{
  Serial.println("Benchmark\tmicro-secs");

  int32_t usecFillScreen = testFillScreen();
  serialOut("Screen fill\t", usecFillScreen, 100, true);

  int32_t usecText = testText();
  serialOut("Text\t", usecText, 3000, true);

  int32_t usecPixels = testPixels();
  serialOut("Pixels\t", usecPixels, 100, true);

  int32_t usecLines = testLines();
  serialOut("Lines\t", usecLines, 100, true);

  int32_t usecFastLines = testFastLines();
  serialOut("Horiz/Vert Lines\t", usecFastLines, 100, true);

  int32_t usecFilledRects = testFilledRects();
  serialOut("Rectangles (filled)\t", usecFilledRects, 100, false);

  int32_t usecRects = testRects();
  serialOut("Rectangles (outline)\t", usecRects, 100, true);

  int32_t usecFilledTrangles = testFilledTriangles();
  serialOut("Triangles (filled)\t", usecFilledTrangles, 100, false);

  int32_t usecTriangles = testTriangles();
  serialOut("Triangles (outline)\t", usecTriangles, 100, true);

  int32_t usecFilledCircles = testFilledCircles(10);
  serialOut("Circles (filled)\t", usecFilledCircles, 100, false);

  int32_t usecCircles = testCircles(10);
  serialOut("Circles (outline)\t", usecCircles, 100, true);

  int32_t usecFilledArcs = testFillArcs();
  serialOut("Arcs (filled)\t", usecFilledArcs, 100, false);

  int32_t usecArcs = testArcs();
  serialOut("Arcs (outline)\t", usecArcs, 100, true);

  int32_t usecFilledRoundRects = testFilledRoundRects();
  serialOut("Rounded rects (filled)\t", usecFilledRoundRects, 100, false);

  int32_t usecRoundRects = testRoundRects();
  serialOut("Rounded rects (outline)\t", usecRoundRects, 100, true);

  Serial.println("Done!");

  uint16_t c = 4;
  int8_t d = 1;
  for (int32_t i = 0; i < h; i++)
  {
    gfx->drawFastHLine(0, i, w, c);
    c += d;
    if (c <= 4 || c >= 11)
    {
      d = -d;
    }
  }

  gfx->setCursor(0, 0);

  gfx->setTextSize(tsa);
  gfx->setTextColor(RGB565_MAGENTA);
  gfx->println("Arduino GFX PDQ");

  if (h > w)
  {
    gfx->setTextSize(tsb);
    gfx->setTextColor(RGB565_LIME);
    gfx->print("\nBenchmark ");
    gfx->setTextSize(tsc);
    if (ds == 12)
    {
      gfx->print("   ");
    }
    gfx->println("micro-secs");
  }

  printnice("Screen fill ", usecFillScreen);
  printnice("Text        ", usecText);
  printnice("Pixels      ", usecPixels);
  printnice("Lines       ", usecLines);
  printnice("H/V Lines   ", usecFastLines);
  printnice("Rectangles F", usecFilledRects);
  printnice("Rectangles  ", usecRects);
  printnice("Triangles F ", usecFilledTrangles);
  printnice("Triangles   ", usecTriangles);
  printnice("Circles F   ", usecFilledCircles);
  printnice("Circles     ", usecCircles);
  printnice("Arcs F      ", usecFilledArcs);
  printnice("Arcs        ", usecArcs);
  printnice("RoundRects F", usecFilledRoundRects);
  printnice("RoundRects  ", usecRoundRects);

  if ((h > w) || (h > 240))
  {
    gfx->setTextSize(tsc);
    gfx->setTextColor(RGB565_LIME);
    gfx->print("\nBenchmark Complete!");
  }

  delay(60 * 1000L);
}

static void serialOut(const char *item, int32_t v, uint32_t d, bool clear)
{
  Serial.print(item);
  if (v < 0)
  {
    Serial.println("N/A");
  }
  else
  {
    Serial.println(v);
  }
  delay(d);
  if (clear)
  {
    gfx->fillScreen(RGB565_BLACK);
  }
}

static void printnice(const char *item, long int v)
{
  gfx->setTextSize(tsb);
  gfx->setTextColor(RGB565_CYAN);
  gfx->print(item);

  gfx->setTextSize(tsc);
  gfx->setTextColor(RGB565_YELLOW);
  if (v < 0)
  {
    gfx->println("      N / A");
  }
  else
  {
    char str[32] = {0};
    sprintf(str, "%ld", v);
    for (char *p = (str + strlen(str)) - 3; p > str; p -= 3)
    {
      memmove(p + 1, p, strlen(p) + 1);
      *p = ',';
    }
    while (strlen(str) < ds)
    {
      memmove(str + 1, str, strlen(str) + 1);
      *str = ' ';
    }
    gfx->println(str);
  }
}

static int32_t testFillScreen()
{
  uint32_t start = micros_start();
  // Shortened this tedious test!
  gfx->fillScreen(RGB565_WHITE);
  gfx->fillScreen(RGB565_RED);
  gfx->fillScreen(RGB565_LIME);
  gfx->fillScreen(RGB565_BLUE);
  gfx->fillScreen(RGB565_BLACK);

  return micros() - start;
}

static int32_t testText()
{
  uint32_t start = micros_start();
  gfx->setCursor(0, 0);

  gfx->setTextSize(1);
  gfx->setTextColor(RGB565_WHITE, RGB565_BLACK);
  gfx->println("Hello World!");

  gfx->setTextSize(2);
  gfx->setTextColor(gfx->color565(0xff, 0x00, 0x00));
  gfx->print("RED ");
  gfx->setTextColor(gfx->color565(0x00, 0xff, 0x00));
  gfx->print("GREEN ");
  gfx->setTextColor(gfx->color565(0x00, 0x00, 0xff));
  gfx->println("BLUE");

  gfx->setTextSize(tsa);
  gfx->setTextColor(RGB565_YELLOW);
  gfx->println(1234.56);

  gfx->setTextColor(RGB565_WHITE);
  gfx->println((w > 128) ? 0xDEADBEEF : 0xDEADBEE, HEX);

  gfx->setTextColor(RGB565_CYAN, RGB565_WHITE);
  gfx->println("Groop,");

  gfx->setTextSize(tsc);
  gfx->setTextColor(RGB565_MAGENTA, RGB565_WHITE);
  gfx->println("I implore thee,");

  gfx->setTextSize(1);
  gfx->setTextColor(RGB565_NAVY, RGB565_WHITE);
  gfx->println("my foonting turlingdromes.");

  gfx->setTextColor(RGB565_DARKGREEN, RGB565_WHITE);
  gfx->println("And hooptiously drangle me");

  gfx->setTextColor(RGB565_DARKCYAN, RGB565_WHITE);
  gfx->println("with crinkly bindlewurdles,");

  gfx->setTextColor(RGB565_MAROON, RGB565_WHITE);
  gfx->println("Or I will rend thee");

  gfx->setTextColor(RGB565_PURPLE, RGB565_WHITE);
  gfx->println("in the gobberwartsb");

  gfx->setTextColor(RGB565_OLIVE, RGB565_WHITE);
  gfx->println("with my blurglecruncheon,");

  gfx->setTextColor(RGB565_DARKGREY, RGB565_WHITE);
  gfx->println("see if I don't!");

  gfx->setTextSize(2);
  gfx->setTextColor(RGB565_RED);
  gfx->println("Size 2");

  gfx->setTextSize(3);
  gfx->setTextColor(RGB565_ORANGE);
  gfx->println("Size 3");

  gfx->setTextSize(4);
  gfx->setTextColor(RGB565_YELLOW);
  gfx->println("Size 4");

  gfx->setTextSize(5);
  gfx->setTextColor(RGB565_GREENYELLOW);
  gfx->println("Size 5");

  gfx->setTextSize(6);
  gfx->setTextColor(RGB565_LIME);
  gfx->println("Size 6");

  gfx->setTextSize(7);
  gfx->setTextColor(RGB565_BLUE);
  gfx->println("Size 7");

  gfx->setTextSize(8);
  gfx->setTextColor(RGB565_PURPLE);
  gfx->println("Size 8");

  gfx->setTextSize(9);
  gfx->setTextColor(RGB565_LIGHTPINK);
  gfx->println("Size 9");

  return micros() - start;
}

static int32_t testPixels()
{
  uint32_t start = micros_start();

  for (int16_t y = 0; y < h; y++)
  {
    for (int16_t x = 0; x < w; x++)
    {
      gfx->drawPixel(x, y, gfx->color565(x << 3, y << 3, x * y));
    }
  }

  return micros() - start;
}

static int32_t testLines()
{
  uint32_t start;
  int32_t x1, y1, x2, y2;

  start = micros_start();

  x1 = y1 = 0;
  y2 = h - 1;
  for (x2 = 0; x2 < w; x2 += 6)
  {
    gfx->drawLine(x1, y1, x2, y2, RGB565_BLUE);
  }

  x2 = w - 1;
  for (y2 = 0; y2 < h; y2 += 6)
  {
    gfx->drawLine(x1, y1, x2, y2, RGB565_BLUE);
  }

  x1 = w - 1;
  y1 = 0;
  y2 = h - 1;
  for (x2 = 0; x2 < w; x2 += 6)
  {
    gfx->drawLine(x1, y1, x2, y2, RGB565_BLUE);
  }

  x2 = 0;
  for (y2 = 0; y2 < h; y2 += 6)
  {
    gfx->drawLine(x1, y1, x2, y2, RGB565_BLUE);
  }

  x1 = 0;
  y1 = h - 1;
  y2 = 0;
  for (x2 = 0; x2 < w; x2 += 6)
  {
    gfx->drawLine(x1, y1, x2, y2, RGB565_BLUE);
  }

  x2 = w - 1;
  for (y2 = 0; y2 < h; y2 += 6)
  {
    gfx->drawLine(x1, y1, x2, y2, RGB565_BLUE);
  }

  x1 = w - 1;
  y1 = h - 1;
  y2 = 0;
  for (x2 = 0; x2 < w; x2 += 6)
  {
    gfx->drawLine(x1, y1, x2, y2, RGB565_BLUE);
  }

  x2 = 0;
  for (y2 = 0; y2 < h; y2 += 6)
  {
    gfx->drawLine(x1, y1, x2, y2, RGB565_BLUE);
  }

  return micros() - start;
}

static int32_t testFastLines()
{
  uint32_t start;
  int32_t x, y;

  start = micros_start();

  for (y = 0; y < h; y += 5)
  {
    gfx->drawFastHLine(0, y, w, RGB565_RED);
  }
  for (x = 0; x < w; x += 5)
  {
    gfx->drawFastVLine(x, 0, h, RGB565_BLUE);
  }

  return micros() - start;
}

static int32_t testFilledRects()
{
  uint32_t start;
  int32_t i, i2;

  start = micros_start();

  for (i = n; i > 0; i -= 6)
  {
    i2 = i / 2;

    gfx->fillRect(cx - i2, cy - i2, i, i, gfx->color565(i, i, 0));
  }

  return micros() - start;
}

static int32_t testRects()
{
  uint32_t start;
  int32_t i, i2;

  start = micros_start();
  for (i = 2; i < n; i += 6)
  {
    i2 = i / 2;
    gfx->drawRect(cx - i2, cy - i2, i, i, RGB565_LIME);
  }

  return micros() - start;
}

static int32_t testFilledCircles(uint8_t radius)
{
  uint32_t start;
  int32_t x, y, r2 = radius * 2;

  start = micros_start();

  for (x = radius; x < w; x += r2)
  {
    for (y = radius; y < h; y += r2)
    {
      gfx->fillCircle(x, y, radius, RGB565_MAGENTA);
    }
  }

  return micros() - start;
}

static int32_t testCircles(uint8_t radius)
{
  uint32_t start;
  int32_t x, y, r2 = radius * 2;
  int32_t w1 = w + radius;
  int32_t h1 = h + radius;

  // Screen is not cleared for this one -- this is
  // intentional and does not affect the reported time.
  start = micros_start();

  for (x = 0; x < w1; x += r2)
  {
    for (y = 0; y < h1; y += r2)
    {
      gfx->drawCircle(x, y, radius, RGB565_WHITE);
    }
  }

  return micros() - start;
}

static int32_t testFillArcs()
{
  int16_t i, r = (360 > cn) ? (360 / cn) : 1;
  uint32_t start = micros_start();

  for (i = 6; i < cn; i += 6)
  {
    gfx->fillArc(cx1, cy1, i, i - 3, 0, i * r, RGB565_RED);
  }

  return micros() - start;
}

static int32_t testArcs()
{
  int16_t i, r = (360 > cn) ? (360 / cn) : 1;
  uint32_t start = micros_start();

  for (i = 6; i < cn; i += 6)
  {
    gfx->drawArc(cx1, cy1, i, i - 3, 0, i * r, RGB565_WHITE);
  }

  return micros() - start;
}

static int32_t testFilledTriangles()
{
  uint32_t start;
  int32_t i;

  start = micros_start();

  for (i = cn1; i > 10; i -= 5)
  {
    gfx->fillTriangle(cx1, cy1 - i, cx1 - i, cy1 + i, cx1 + i, cy1 + i,
                      gfx->color565(0, i, i));
  }

  return micros() - start;
}

static int32_t testTriangles()
{
  uint32_t start;
  int32_t i;

  start = micros_start();

  for (i = 0; i < cn; i += 5)
  {
    gfx->drawTriangle(
        cx1, cy1 - i,     // peak
        cx1 - i, cy1 + i, // bottom left
        cx1 + i, cy1 + i, // bottom right
        gfx->color565(0, 0, i));
  }

  return micros() - start;
}

static int32_t testFilledRoundRects()
{
  uint32_t start;
  int32_t i, i2;

  start = micros_start();

  for (i = n1; i > 20; i -= 6)
  {
    i2 = i / 2;
    gfx->fillRoundRect(cx - i2, cy - i2, i, i, i / 8, gfx->color565(0, i, 0));
  }

  return micros() - start;
}

static int32_t testRoundRects()
{
  uint32_t start;
  int32_t i, i2;

  start = micros_start();

  for (i = 20; i < n1; i += 6)
  {
    i2 = i / 2;
    gfx->drawRoundRect(cx - i2, cy - i2, i, i, i / 8, gfx->color565(i, 0, 0));
  }

  return micros() - start;
}

/***************************************************
  Original sketch text:

  This is an example sketch for the Adafruit 2.2" SPI display.
  This library works with the Adafruit 2.2" TFT Breakout w/SD card
  ----> http://www.adafruit.com/products/1480

  Check out the links above for our tutorials and wiring diagrams
  These displays use SPI to communicate, 4 or 5 pins are required to
  interface (RST is optional)
  Adafruit invests time and resources providing this open source code,
  please support Adafruit and open-source hardware by purchasing
  products from Adafruit!

  Written by Limor Fried/Ladyada for Adafruit Industries.
  MIT license, all text above must be included in any redistribution
 ****************************************************/
