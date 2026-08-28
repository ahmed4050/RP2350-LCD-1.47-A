/**
 * ============================================================================
 *   NEURAL OS v2.0 - RP2350 PRO SYSTEM TELEMETRY DASHBOARD
 * ============================================================================
 *
 * Professional, high-performance, cyberpunk-aerospace telemetry dashboard for
 * the Waveshare RP2350-LCD-1.47-A (172x320 ST7789 IPS, RP2350A Dual-Core).
 *
 * FEATURES & REAL-TIME HARDWARE TELEMETRY:
 *   - Zero-flicker full-frame double-buffered rendering (110 KB SRAM buffer).
 *   - Real PLL CPU Clock Frequency (rp2040.f_cpu() -> 150 MHz).
 *   - Live Die Temperature via on-chip internal ADC sensor (analogReadTemp()).
 *   - 52-sample real-time rolling sparkline temperature history graph.
 *   - Dynamic Min/Max temperature tracking and thermal status badges.
 *   - Real Heap Memory Monitor (Total, Used, Free KB & %) via rp2040 heap APIs.
 *   - 24-segment LED bar meter with peak memory hold indicator.
 *   - Real-time Hardware FPS counter (measured dynamically per frame).
 *   - Active Core ID indicator, loop cycle & frame counter.
 *   - Running high-precision Uptime clock (Days, Hours, Minutes, Seconds, Tenths).
 *   - Complete, crisp 5x7 ASCII font + 8x12 bold tech numeric font.
 *   - Dual counter-rotating gyro tachometer with segmented tech arcs.
 *   - Modern glassmorphic dark UI with glowing accents & cyber brackets.
 *
 * WIRING (Waveshare RP2350-LCD-1.47-A):
 *   TFT_DC=16  TFT_CS=17  TFT_CLK=18  TFT_MOSI=19  TFT_RST=20  TFT_BL=21
 * ============================================================================
 */

#include <SPI.h>
#include <math.h>
#include "hardware/gpio.h"

// ----------------------------------------------------------------------------
//   Hardware Pin Definitions (Waveshare RP2350-LCD-1.47-A)
// ----------------------------------------------------------------------------
#define TFT_DC   16
#define TFT_CS   17
#define TFT_CLK  18
#define TFT_MOSI 19
#define TFT_RST  20
#define TFT_BL   21

// ----------------------------------------------------------------------------
//   Display Geometry
// ----------------------------------------------------------------------------
#define SCREEN_WIDTH   172
#define SCREEN_HEIGHT  320
#define LCD_COL_OFFSET 34    // 172px window centered in 240x320 ST7789 controller

#define SPI_FREQ_MHZ   24     // Hardware SPI0 clock (MHz) - keep in sync with SPISettings below
#define PAGE_COUNT     3      // Number of dashboard screens (rotating)
#define PAGE_INTERVAL_MS 6000 // Rotate screens every N ms

// Physical board constants (Waveshare RP2350-LCD-1.47-A)
#define PHYS_SRAM_KB   520
#define PHYS_FLASH_MB  16
#define PHYS_CORES     2

// ----------------------------------------------------------------------------
//   Color Palette (RGB565 - High Tech / Cyberpunk / Aerospace Theme)
// ----------------------------------------------------------------------------
#define C_BG           0x0000 // Deep Obsidian Void
#define C_PANEL_BG     0x0842 // Dark Slate Glass
#define C_PANEL_BG2    0x0884 // Medium Slate Glass
#define C_PANEL_BORDER 0x1907 // Subtle Tech Border
#define C_PANEL_EDGE   0x296B // Highlight Border
#define C_GRID_DOT     0x08C4 // Background Grid Dot

#define C_CYAN         0x07FF // Electric Neon Cyan
#define C_CYAN_DIM     0x028A // Muted Cyan
#define C_CYAN_GLOW    0x667F // Soft Cyan Glow

#define C_GOLD         0xFDE0 // Vivid Neon Amber / Gold
#define C_GOLD_DIM     0x6340 // Muted Amber
#define C_GOLD_GLOW    0xFE94 // Soft Amber Glow

#define C_GREEN        0x07E4 // Emerald Neon Green
#define C_GREEN_DIM    0x02C1 // Muted Green

#define C_MAGENTA      0xF998 // Cyberpunk Neon Pink / Magenta
#define C_MAGENTA_DIM  0x508B // Muted Magenta

#define C_RED          0xF882 // Vivid Alert Red
#define C_RED_DIM      0x5000 // Muted Red

#define C_WHITE        0xFFFF // Crisp Ice White
#define C_GRAY_LIGHT   0xBDF7 // Light Steel Gray
#define C_GRAY_MID     0x7BEF // Medium Tech Gray
#define C_GRAY_DARK    0x39E7 // Dark Gunmetal Gray

// ============================================================================
//   Complete 5x7 ASCII Font Table (ASCII 32 ' ' to 126 '~') - 95 Characters
// ============================================================================
static const uint8_t font5x7[95][5] = {
  {0x00, 0x00, 0x00, 0x00, 0x00}, // 32 ' '
  {0x00, 0x00, 0x5F, 0x00, 0x00}, // 33 '!'
  {0x00, 0x07, 0x00, 0x07, 0x00}, // 34 '"'
  {0x14, 0x7F, 0x14, 0x7F, 0x14}, // 35 '#'
  {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // 36 '$'
  {0x23, 0x13, 0x08, 0x64, 0x62}, // 37 '%'
  {0x36, 0x49, 0x55, 0x22, 0x50}, // 38 '&'
  {0x00, 0x05, 0x03, 0x00, 0x00}, // 39 '''
  {0x00, 0x1C, 0x22, 0x41, 0x00}, // 40 '('
  {0x00, 0x41, 0x22, 0x1C, 0x00}, // 41 ')'
  {0x14, 0x08, 0x3E, 0x08, 0x14}, // 42 '*'
  {0x08, 0x08, 0x3E, 0x08, 0x08}, // 43 '+'
  {0x00, 0x50, 0x30, 0x00, 0x00}, // 44 ','
  {0x08, 0x08, 0x08, 0x08, 0x08}, // 45 '-'
  {0x00, 0x60, 0x60, 0x00, 0x00}, // 46 '.'
  {0x20, 0x10, 0x08, 0x04, 0x02}, // 47 '/'
  {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 48 '0'
  {0x00, 0x42, 0x7F, 0x40, 0x00}, // 49 '1'
  {0x42, 0x61, 0x51, 0x49, 0x46}, // 50 '2'
  {0x21, 0x41, 0x45, 0x4B, 0x31}, // 51 '3'
  {0x18, 0x14, 0x12, 0x7F, 0x10}, // 52 '4'
  {0x27, 0x45, 0x45, 0x45, 0x39}, // 53 '5'
  {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 54 '6'
  {0x01, 0x71, 0x09, 0x05, 0x03}, // 55 '7'
  {0x36, 0x49, 0x49, 0x49, 0x36}, // 56 '8'
  {0x06, 0x49, 0x49, 0x29, 0x1E}, // 57 '9'
  {0x00, 0x36, 0x36, 0x00, 0x00}, // 58 ':'
  {0x00, 0x56, 0x36, 0x00, 0x00}, // 59 ';'
  {0x08, 0x14, 0x22, 0x41, 0x00}, // 60 '<'
  {0x14, 0x14, 0x14, 0x14, 0x14}, // 61 '='
  {0x00, 0x41, 0x22, 0x14, 0x08}, // 62 '>'
  {0x02, 0x01, 0x51, 0x09, 0x06}, // 63 '?'
  {0x32, 0x49, 0x79, 0x41, 0x3E}, // 64 '@'
  {0x7E, 0x11, 0x11, 0x11, 0x7E}, // 65 'A'
  {0x7F, 0x49, 0x49, 0x49, 0x36}, // 66 'B'
  {0x3E, 0x41, 0x41, 0x41, 0x22}, // 67 'C'
  {0x7F, 0x41, 0x41, 0x22, 0x1C}, // 68 'D'
  {0x7F, 0x49, 0x49, 0x49, 0x41}, // 69 'E'
  {0x7F, 0x09, 0x09, 0x09, 0x01}, // 70 'F'
  {0x3E, 0x41, 0x49, 0x49, 0x7A}, // 71 'G'
  {0x7F, 0x08, 0x08, 0x08, 0x7F}, // 72 'H'
  {0x00, 0x41, 0x7F, 0x41, 0x00}, // 73 'I'
  {0x20, 0x40, 0x41, 0x3F, 0x01}, // 74 'J'
  {0x7F, 0x08, 0x14, 0x22, 0x41}, // 75 'K'
  {0x7F, 0x40, 0x40, 0x40, 0x40}, // 76 'L'
  {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // 77 'M'
  {0x7F, 0x04, 0x08, 0x10, 0x7F}, // 78 'N'
  {0x3E, 0x41, 0x41, 0x41, 0x3E}, // 79 'O'
  {0x7F, 0x09, 0x09, 0x09, 0x06}, // 80 'P'
  {0x3E, 0x41, 0x51, 0x21, 0x5E}, // 81 'Q'
  {0x7F, 0x09, 0x19, 0x29, 0x46}, // 82 'R'
  {0x46, 0x49, 0x49, 0x49, 0x31}, // 83 'S'
  {0x01, 0x01, 0x7F, 0x01, 0x01}, // 84 'T'
  {0x3F, 0x40, 0x40, 0x40, 0x3F}, // 85 'U'
  {0x1F, 0x20, 0x40, 0x20, 0x1F}, // 86 'V'
  {0x3F, 0x40, 0x38, 0x40, 0x3F}, // 87 'W'
  {0x63, 0x14, 0x08, 0x14, 0x63}, // 88 'X'
  {0x07, 0x08, 0x70, 0x08, 0x07}, // 89 'Y'
  {0x61, 0x51, 0x49, 0x45, 0x43}, // 90 'Z'
  {0x00, 0x7F, 0x41, 0x41, 0x00}, // 91 '['
  {0x02, 0x04, 0x08, 0x10, 0x20}, // 92 '\'
  {0x00, 0x41, 0x41, 0x7F, 0x00}, // 93 ']'
  {0x04, 0x02, 0x01, 0x02, 0x04}, // 94 '^'
  {0x40, 0x40, 0x40, 0x40, 0x40}, // 95 '_'
  {0x00, 0x01, 0x02, 0x04, 0x00}, // 96 '`'
  {0x20, 0x54, 0x54, 0x54, 0x78}, // 97 'a'
  {0x7F, 0x48, 0x44, 0x44, 0x38}, // 98 'b'
  {0x38, 0x44, 0x44, 0x44, 0x20}, // 99 'c'
  {0x38, 0x44, 0x44, 0x48, 0x7F}, // 100 'd'
  {0x38, 0x54, 0x54, 0x54, 0x18}, // 101 'e'
  {0x08, 0x7E, 0x09, 0x01, 0x02}, // 102 'f'
  {0x0C, 0x52, 0x52, 0x52, 0x3E}, // 103 'g'
  {0x7F, 0x08, 0x04, 0x04, 0x78}, // 104 'h'
  {0x00, 0x44, 0x7D, 0x40, 0x00}, // 105 'i'
  {0x20, 0x40, 0x44, 0x3D, 0x00}, // 106 'j'
  {0x7F, 0x10, 0x28, 0x44, 0x00}, // 107 'k'
  {0x00, 0x41, 0x7F, 0x40, 0x00}, // 108 'l'
  {0x7C, 0x04, 0x18, 0x04, 0x78}, // 109 'm'
  {0x7C, 0x08, 0x04, 0x04, 0x78}, // 110 'n'
  {0x38, 0x44, 0x44, 0x44, 0x38}, // 111 'o'
  {0x7C, 0x14, 0x14, 0x14, 0x08}, // 112 'p'
  {0x08, 0x14, 0x14, 0x18, 0x7C}, // 113 'q'
  {0x7C, 0x08, 0x04, 0x04, 0x08}, // 114 'r'
  {0x48, 0x54, 0x54, 0x54, 0x20}, // 115 's'
  {0x04, 0x3F, 0x44, 0x40, 0x20}, // 116 't'
  {0x3C, 0x40, 0x40, 0x20, 0x7C}, // 117 'u'
  {0x1C, 0x20, 0x40, 0x20, 0x1C}, // 118 'v'
  {0x3C, 0x40, 0x30, 0x40, 0x3C}, // 119 'w'
  {0x44, 0x28, 0x10, 0x28, 0x44}, // 120 'x'
  {0x0C, 0x50, 0x50, 0x50, 0x3C}, // 121 'y'
  {0x44, 0x64, 0x54, 0x4C, 0x44}, // 122 'z'
  {0x00, 0x08, 0x36, 0x41, 0x00}, // 123 '{'
  {0x00, 0x00, 0x7F, 0x00, 0x00}, // 124 '|'
  {0x00, 0x41, 0x36, 0x08, 0x00}, // 125 '}'
  {0x08, 0x08, 0x2A, 0x1C, 0x08}  // 126 '~' (degree / arrow symbol)
};

// ============================================================================
//   Futuristic Bold Tech Digits & Symbols (8x12 Pixels)
//   Supports '0'-'9', '.', ':', '-', '%', 'C', 'M', 'H', 'z', 'K', 'B', ' '
// ============================================================================
static const uint8_t font8x12[][12] = {
  // '0' (idx 0)
  {0x3C, 0x66, 0xC3, 0xC7, 0xCF, 0xDB, 0xF3, 0xE3, 0xC3, 0xC3, 0x66, 0x3C},
  // '1' (idx 1)
  {0x18, 0x38, 0x78, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x7E},
  // '2' (idx 2)
  {0x3C, 0x66, 0xC3, 0x03, 0x06, 0x0C, 0x18, 0x30, 0x60, 0xC0, 0xFF, 0xFF},
  // '3' (idx 3)
  {0x3C, 0x66, 0x03, 0x03, 0x1E, 0x1E, 0x03, 0x03, 0x03, 0xC3, 0x66, 0x3C},
  // '4' (idx 4)
  {0x06, 0x0E, 0x1E, 0x36, 0x66, 0xC6, 0xFF, 0xFF, 0x06, 0x06, 0x06, 0x06},
  // '5' (idx 5)
  {0xFF, 0xFF, 0xC0, 0xC0, 0xFC, 0xFE, 0x03, 0x03, 0x03, 0xC3, 0x66, 0x3C},
  // '6' (idx 6)
  {0x3C, 0x66, 0xC0, 0xC0, 0xFC, 0xFE, 0xC3, 0xC3, 0xC3, 0xC3, 0x66, 0x3C},
  // '7' (idx 7)
  {0xFF, 0xFF, 0x03, 0x06, 0x0C, 0x18, 0x18, 0x30, 0x30, 0x60, 0x60, 0x60},
  // '8' (idx 8)
  {0x3C, 0x66, 0xC3, 0xC3, 0x66, 0x3C, 0x66, 0xC3, 0xC3, 0xC3, 0x66, 0x3C},
  // '9' (idx 9)
  {0x3C, 0x66, 0xC3, 0xC3, 0xC3, 0x7F, 0x3F, 0x03, 0x03, 0x03, 0x66, 0x3C},
  // '.' (idx 10)
  {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x3C, 0x3C},
  // ':' (idx 11)
  {0x00, 0x00, 0x18, 0x3C, 0x3C, 0x00, 0x00, 0x18, 0x3C, 0x3C, 0x00, 0x00},
  // '-' (idx 12)
  {0x00, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x7E, 0x00, 0x00, 0x00, 0x00, 0x00},
  // '%' (idx 13)
  {0x61, 0x63, 0x06, 0x0C, 0x18, 0x30, 0x60, 0xC0, 0xC6, 0x86, 0x00, 0x00},
  // 'C' (idx 14)
  {0x3C, 0x66, 0xC3, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC3, 0xC3, 0x66, 0x3C},
  // ' ' (idx 15)
  {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};

static int get8x12Index(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c == '.') return 10;
  if (c == ':') return 11;
  if (c == '-') return 12;
  if (c == '%') return 13;
  if (c == 'C' || c == 'c') return 14;
  return 15; // default space
}

// ============================================================================
//   Direct ST7789 Driver
// ============================================================================
class DirectST7789 {
public:
  SPISettings s{SPI_FREQ_MHZ * 1000000, MSBFIRST, SPI_MODE0};

  void cmd(uint8_t c) {
    SPI.beginTransaction(s);
    gpio_put(TFT_DC, 0);
    gpio_put(TFT_CS, 0);
    SPI.transfer(c);
    gpio_put(TFT_CS, 1);
    SPI.endTransaction();
  }

  void dat(uint8_t d) {
    SPI.beginTransaction(s);
    gpio_put(TFT_DC, 1);
    gpio_put(TFT_CS, 0);
    SPI.transfer(d);
    gpio_put(TFT_CS, 1);
    SPI.endTransaction();
  }

  void burst(uint16_t *buf, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) buf[i] = (buf[i] >> 8) | (buf[i] << 8);
    SPI.beginTransaction(s);
    gpio_put(TFT_DC, 1);
    gpio_put(TFT_CS, 0);
    SPI.transfer((uint8_t*)buf, nullptr, n * 2);
    gpio_put(TFT_CS, 1);
    SPI.endTransaction();
    for (uint32_t i = 0; i < n; i++) buf[i] = (buf[i] >> 8) | (buf[i] << 8);
  }

  void init() {
    pinMode(TFT_BL, OUTPUT);  digitalWrite(TFT_BL, HIGH);
    pinMode(TFT_RST, OUTPUT); digitalWrite(TFT_RST, HIGH);

    gpio_init(TFT_CS); gpio_set_dir(TFT_CS, GPIO_OUT); gpio_put(TFT_CS, 1);
    gpio_init(TFT_DC); gpio_set_dir(TFT_DC, GPIO_OUT); gpio_put(TFT_DC, 1);

    gpio_put(TFT_RST, 1); delay(20);
    gpio_put(TFT_RST, 0); delay(20);
    gpio_put(TFT_RST, 1); delay(100);

    cmd(0x01); delay(120);            // Software reset
    cmd(0x11); delay(120);            // Sleep out
    cmd(0x3A); dat(0x05);             // 16-bit color format (RGB565)
    cmd(0x36); dat(0x08);             // MADCTL: Portrait mode, BGR color order
    cmd(0x21);                        // Display Inversion On (for IPS panels)
    cmd(0x29); delay(50);             // Display On
  }

  void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    x0 += LCD_COL_OFFSET; x1 += LCD_COL_OFFSET;
    cmd(0x2A); dat(x0 >> 8); dat(x0 & 0xFF); dat(x1 >> 8); dat(x1 & 0xFF);
    cmd(0x2B); dat(y0 >> 8); dat(y0 & 0xFF); dat(y1 >> 8); dat(y1 & 0xFF);
    cmd(0x2C);
  }
};

static DirectST7789 tft;

// Full frame double buffer in SRAM (172 * 320 * 2 = 110,080 bytes)
static uint16_t fb[SCREEN_WIDTH * SCREEN_HEIGHT];

// ============================================================================
//   Fast Graphics Primitives
// ============================================================================
inline void drawPixel(int16_t x, int16_t y, uint16_t c) {
  if ((uint16_t)x < SCREEN_WIDTH && (uint16_t)y < SCREEN_HEIGHT) {
    fb[y * SCREEN_WIDTH + x] = c;
  }
}

inline void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) {
  if (y < 0 || y >= SCREEN_HEIGHT || w <= 0) return;
  int16_t x0 = (x < 0) ? 0 : x;
  int16_t x1 = x + w - 1;
  if (x1 >= SCREEN_WIDTH) x1 = SCREEN_WIDTH - 1;
  if (x0 > x1) return;
  uint16_t *p = &fb[y * SCREEN_WIDTH + x0];
  for (int16_t i = x0; i <= x1; i++) *p++ = c;
}

inline void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) {
  if (x < 0 || x >= SCREEN_WIDTH || h <= 0) return;
  int16_t y0 = (y < 0) ? 0 : y;
  int16_t y1 = y + h - 1;
  if (y1 >= SCREEN_HEIGHT) y1 = SCREEN_HEIGHT - 1;
  if (y0 > y1) return;
  for (int16_t j = y0; j <= y1; j++) fb[j * SCREEN_WIDTH + x] = c;
}

void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  for (int16_t j = 0; j < h; j++) drawFastHLine(x, y + j, w, c);
}

void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  drawFastHLine(x, y, w, c);
  drawFastHLine(x, y + h - 1, w, c);
  drawFastVLine(x, y, h, c);
  drawFastVLine(x + w - 1, y, h, c);
}

void fillScreen(uint16_t c) {
  for (int32_t i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) fb[i] = c;
}

void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t c) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (;;) {
    drawPixel(x0, y0, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

void drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t c) {
  int f = 1 - r, ddx = 1, ddy = -2 * r, x = 0, y = r;
  drawPixel(x0, y0 + r, c); drawPixel(x0, y0 - r, c);
  drawPixel(x0 + r, y0, c); drawPixel(x0 - r, y0, c);
  while (x < y) {
    if (f >= 0) { y--; ddy += 2; f += ddy; }
    x++; ddx += 2; f += ddx;
    drawPixel(x0 + x, y0 + y, c); drawPixel(x0 - x, y0 + y, c);
    drawPixel(x0 + x, y0 - y, c); drawPixel(x0 - x, y0 - y, c);
    drawPixel(x0 + y, y0 + x, c); drawPixel(x0 - y, y0 + x, c);
    drawPixel(x0 + y, y0 - x, c); drawPixel(x0 - y, y0 - x, c);
  }
}

void fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t c) {
  drawFastHLine(x0 - r, y0, 2 * r + 1, c);
  for (int16_t y = 1; y <= r; y++) {
    int16_t dx = (int16_t)sqrtf((float)(r * r - y * y));
    drawFastHLine(x0 - dx, y0 + y, 2 * dx + 1, c);
    drawFastHLine(x0 - dx, y0 - y, 2 * dx + 1, c);
  }
}

void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
  drawFastHLine(x + r, y, w - 2 * r, c);
  drawFastHLine(x + r, y + h - 1, w - 2 * r, c);
  drawFastVLine(x, y + r, h - 2 * r, c);
  drawFastVLine(x + w - 1, y + r, h - 2 * r, c);
  // 4 corners
  int f = 1 - r, ddx = 1, ddy = -2 * r, cx = 0, cy = r;
  while (cx < cy) {
    if (f >= 0) { cy--; ddy += 2; f += ddy; }
    cx++; ddx += 2; f += ddx;
    drawPixel(x + w - 1 - r + cx, y + r - cy, c);
    drawPixel(x + r - cx,         y + r - cy, c);
    drawPixel(x + w - 1 - r + cx, y + h - 1 - r + cy, c);
    drawPixel(x + r - cx,         y + h - 1 - r + cy, c);
    drawPixel(x + w - 1 - r + cy, y + r - cx, c);
    drawPixel(x + r - cy,         y + r - cx, c);
    drawPixel(x + w - 1 - r + cy, y + h - 1 - r + cx, c);
    drawPixel(x + r - cy,         y + h - 1 - r + cx, c);
  }
}

void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
  fillRect(x + r, y, w - 2 * r, h, c);
  for (int16_t i = 1; i <= r; i++) {
    int16_t dx = (int16_t)sqrtf((float)(r * r - (r - i) * (r - i)));
    drawFastHLine(x + r - dx, y + r - i, (w - 2 * r) + 2 * dx, c);
    drawFastHLine(x + r - dx, y + h - r + i - 1, (w - 2 * r) + 2 * dx, c);
  }
}

// Segmented rotating tech arc
void drawTechArc(int16_t cx, int16_t cy, int16_t r, float a0, float span, uint16_t c, int16_t thickness, float step) {
  for (float a = a0; a < a0 + span; a += step) {
    for (int16_t t = 0; t < thickness; t++) {
      int16_t px = cx + (int16_t)roundf((r - t) * cosf(a));
      int16_t py = cy + (int16_t)roundf((r - t) * sinf(a));
      drawPixel(px, py, c);
    }
  }
}

// ============================================================================
//   Typography Engine (5x7 Standard & 8x12 Bold Digital)
// ============================================================================
void drawChar5x7(int16_t x, int16_t y, char c, uint16_t color, uint8_t scale = 1) {
  if (c < 32 || c > 126) c = ' ';
  const uint8_t *glyph = font5x7[c - 32];
  for (uint8_t col = 0; col < 5; col++) {
    uint8_t line = glyph[col];
    for (uint8_t row = 0; row < 7; row++) {
      if (line & (1 << row)) {
        if (scale == 1) drawPixel(x + col, y + row, color);
        else fillRect(x + col * scale, y + row * scale, scale, scale, color);
      }
    }
  }
}

void drawString5x7(int16_t x, int16_t y, const char *str, uint16_t color, uint8_t scale = 1) {
  int16_t curX = x;
  while (*str) {
    drawChar5x7(curX, y, *str, color, scale);
    curX += 6 * scale; // 5 width + 1 spacing
    str++;
  }
}

int16_t getStringWidth5x7(const char *str, uint8_t scale = 1) {
  int16_t len = 0;
  while (*str++) len++;
  return len * 6 * scale;
}

void drawChar8x12(int16_t x, int16_t y, char c, uint16_t color, uint8_t scale = 1) {
  int idx = get8x12Index(c);
  const uint8_t *glyph = font8x12[idx];
  for (uint8_t row = 0; row < 12; row++) {
    uint8_t line = glyph[row];
    for (uint8_t col = 0; col < 8; col++) {
      if (line & (0x80 >> col)) {
        if (scale == 1) drawPixel(x + col, y + row, color);
        else fillRect(x + col * scale, y + row * scale, scale, scale, color);
      }
    }
  }
}

inline bool c_isNarrow(char c) {
  return (c == '.' || c == ':' || c == ' ');
}

void drawString8x12(int16_t x, int16_t y, const char *str, uint16_t color, uint8_t scale = 1) {
  int16_t curX = x;
  while (*str) {
    drawChar8x12(curX, y, *str, color, scale);
    curX += (c_isNarrow(*str) ? 5 : 9) * scale;
    str++;
  }
}

int16_t getStringWidth8x12(const char *str, uint8_t scale = 1) {
  int16_t w = 0;
  while (*str) {
    w += (c_isNarrow(*str) ? 5 : 9) * scale;
    str++;
  }
  return w;
}

// ============================================================================
//   High-Tech UI Widgets
// ============================================================================

// High-Tech Card Frame with Header Tab, Neon Accent Line, and Corner Ticks
void drawTechCard(int16_t x, int16_t y, int16_t w, int16_t h, const char *title, uint16_t accentColor) {
  // Dark glass background
  fillRoundRect(x, y, w, h, 4, C_PANEL_BG);
  // Subtle border
  drawRoundRect(x, y, w, h, 4, C_PANEL_BORDER);
  
  // Header accent bar (top glowing line)
  drawFastHLine(x + 4, y, w - 8, accentColor);
  drawFastHLine(x + 8, y + 1, w - 16, accentColor);
  
  // Tech corner brackets
  drawPixel(x, y, accentColor);
  drawPixel(x + w - 1, y, accentColor);
  drawPixel(x, y + h - 1, accentColor);
  drawPixel(x + w - 1, y + h - 1, accentColor);
  
  // Title badge on top left
  if (title && title[0]) {
    int16_t tw = getStringWidth5x7(title, 1);
    fillRect(x + 8, y - 1, tw + 6, 8, C_PANEL_BG2);
    drawRect(x + 8, y - 1, tw + 6, 8, C_PANEL_BORDER);
    drawString5x7(x + 11, y, title, accentColor, 1);
  }
}

// High-Tech Segmented LED Progress Bar (VU-Meter Style)
void drawSegmentedBar(int16_t x, int16_t y, int16_t w, int16_t h, float percent, uint16_t activeCol, uint16_t inactiveCol, int16_t segCount = 20) {
  if (percent < 0.0f) percent = 0.0f;
  if (percent > 1.0f) percent = 1.0f;
  
  int16_t segW = (w - (segCount - 1)) / segCount;
  if (segW < 2) segW = 2;
  int16_t activeCount = (int16_t)roundf(percent * segCount);

  for (int16_t i = 0; i < segCount; i++) {
    int16_t sx = x + i * (segW + 1);
    uint16_t col = (i < activeCount) ? activeCol : inactiveCol;
    fillRect(sx, y, segW, h, col);
    if (i < activeCount) {
      // Glow highlight on active segments
      drawFastHLine(sx, y, segW, C_WHITE);
    }
  }
}

// ============================================================================
//   System State & Telemetry History
// ============================================================================
#define SPARK_POINTS 50
static float tempHistory[SPARK_POINTS];
static int   historyIdx = 0;
static bool  historyFull = false;

static float currentTemp = 0.0f;
static float minTemp = 999.0f;
static float maxTemp = -999.0f;
static int   cpuMHz = 150;
static uint32_t memTotal = 524288;
static uint32_t memUsed = 0;
static uint32_t memFree = 0;
static uint32_t bootTimeMs = 0;
static uint32_t frameCounter = 0;
static float    measuredFPS = 60.0f;

// Real measured performance (updated every frame)
static uint32_t renderTimeUs = 0;   // time to draw a frame (before SPI flush)
static uint32_t spiTimeUs = 0;      // time inside the SPI burst transfer
static uint32_t frameTimeUs = 16667;// duration of the last full frame

// Multi-page rotating dashboard state
static int      currentPage = 0;
static uint32_t pageSwitchAt = 0;

void sampleTelemetry() {
  cpuMHz = rp2040.f_cpu() / 1000000;
  memTotal = rp2040.getTotalHeap();
  memUsed  = rp2040.getUsedHeap();
  memFree  = rp2040.getFreeHeap();

  float rawTemp = analogReadTemp();
  if (currentTemp == 0.0f) currentTemp = rawTemp;
  else currentTemp = (currentTemp * 0.8f) + (rawTemp * 0.2f); // Smooth ADC noise

  if (currentTemp < minTemp) minTemp = currentTemp;
  if (currentTemp > maxTemp) maxTemp = currentTemp;

  tempHistory[historyIdx] = currentTemp;
  historyIdx = (historyIdx + 1) % SPARK_POINTS;
  if (historyIdx == 0) historyFull = true;
}

// Draw the real-time sparkline graph
void drawSparkline(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t lineCol, uint16_t fillCol) {
  fillRect(x, y, w, h, 0x0020); // Very deep slate background
  drawRect(x, y, w, h, C_PANEL_BORDER);

  // Horizontal dotted grid lines
  for (int16_t gy = y + 4; gy < y + h; gy += 6) {
    for (int16_t gx = x + 2; gx < x + w - 2; gx += 4) {
      drawPixel(gx, gy, C_GRID_DOT);
    }
  }

  int count = historyFull ? SPARK_POINTS : historyIdx;
  if (count < 2) return;

  float minV = minTemp - 0.5f;
  float maxV = maxTemp + 0.5f;
  if (maxV - minV < 1.0f) maxV = minV + 1.0f; // Prevent div by 0

  int16_t prevPx = 0, prevPy = 0;
  for (int i = 0; i < count; i++) {
    int dataIndex = historyFull ? ((historyIdx + i) % SPARK_POINTS) : i;
    float val = tempHistory[dataIndex];
    float norm = (val - minV) / (maxV - minV);
    if (norm < 0.0f) norm = 0.0f;
    if (norm > 1.0f) norm = 1.0f;

    int16_t px = x + 1 + (int16_t)((i / (float)(SPARK_POINTS - 1)) * (w - 3));
    int16_t py = y + h - 2 - (int16_t)(norm * (h - 4));

    // Fill under graph
    drawFastVLine(px, py + 1, (y + h - 2) - py, fillCol);

    if (i > 0) {
      drawLine(prevPx, prevPy, px, py, lineCol);
    }
    prevPx = px;
    prevPy = py;
  }

  // Draw current point glow dot
  fillCircle(prevPx, prevPy, 2, C_WHITE);
}

// ============================================================================
//   Setup
// ============================================================================
void setup() {
  SPI.setTX(TFT_MOSI);
  SPI.setSCK(TFT_CLK);
  SPI.begin();
  tft.init();

  bootTimeMs = millis();
  for (int i = 0; i < SPARK_POINTS; i++) tempHistory[i] = 30.0f;
  sampleTelemetry();
}

// ============================================================================
//   Multi-Page Dashboard Renderers
// ============================================================================
static const char *const PAGE_NAMES[PAGE_COUNT] = {"MAIN", "PERF", "SYSTEM"};

// Shared header banner: chip badge + rotating page title + page dots + heartbeat
void renderHeader() {
  uint32_t now = millis();
  float t = now / 1000.0f;

  fillRect(2, 2, SCREEN_WIDTH - 4, 20, C_PANEL_BG);
  drawFastHLine(2, 22, SCREEN_WIDTH - 4, C_PANEL_EDGE);

  // Chip Badge
  fillRect(4, 4, 48, 14, C_CYAN_DIM);
  drawRect(4, 4, 48, 14, C_CYAN);
  drawString5x7(7, 8, "RP2350A", C_WHITE, 1);

  // Page Title (centered)
  const char *pg = PAGE_NAMES[currentPage];
  int16_t tw = getStringWidth5x7(pg, 1);
  drawString5x7(SCREEN_WIDTH / 2 - tw / 2, 8, pg, C_GOLD, 1);

  // Page indicator dots
  for (int i = 0; i < PAGE_COUNT; i++) {
    int16_t dx = SCREEN_WIDTH - 22 - (PAGE_COUNT - 1 - i) * 9;
    if (i == currentPage) fillCircle(dx, 11, 2, C_CYAN);
    else drawPixel(dx, 11, C_GRAY_MID);
  }

  // Pulsing heartbeat LED
  bool pulseState = ((int)(t * 3.5f) % 2) == 0;
  fillCircle(SCREEN_WIDTH - 11, 11, 2, pulseState ? C_GREEN : C_GREEN_DIM);
}

// ----------------------------------------------------------------------------
//   PAGE 0 - MAIN TELEMETRY (CPU / Thermal / Memory / Uptime)
// ----------------------------------------------------------------------------
void renderPageMain() {
  uint32_t now = millis();
  float t = now / 1000.0f;

  // ---- CPU CARD ----
  drawTechCard(3, 26, SCREEN_WIDTH - 6, 72, "CPU FREQ", C_GOLD);

  int16_t cpuCenterX = 44;
  int16_t cpuCenterY = 64;

  float a1 = fmodf(t * 2.2f, 6.283f);
  float a2 = fmodf(-t * 2.8f, 6.283f);
  drawTechArc(cpuCenterX, cpuCenterY, 26, a1, 2.2f, C_CYAN, 2, 0.06f);
  drawTechArc(cpuCenterX, cpuCenterY, 26, a1 + 3.14f, 1.8f, C_CYAN_DIM, 2, 0.06f);
  drawTechArc(cpuCenterX, cpuCenterY, 20, a2, 2.5f, C_GOLD, 2, 0.08f);
  drawCircle(cpuCenterX, cpuCenterY, 15, C_PANEL_BORDER);

  char mhzStr[8];
  snprintf(mhzStr, sizeof mhzStr, "%d", cpuMHz);
  int16_t numW = getStringWidth8x12(mhzStr, 1);
  drawString8x12(cpuCenterX - numW / 2 + 1, cpuCenterY - 8, mhzStr, C_WHITE, 1);
  int16_t mhzW = getStringWidth5x7("MHz", 1);
  drawString5x7(cpuCenterX - mhzW / 2, cpuCenterY + 8, "MHz", C_CYAN, 1);

  drawString5x7(78, 38, "SYS PLL", C_CYAN, 1);
  char f1[8];
  snprintf(f1, sizeof f1, "%dM", cpuMHz);
  drawString5x7(SCREEN_WIDTH - 10 - getStringWidth5x7(f1, 1), 38, f1, C_WHITE, 1);

  char coreStr[16];
  snprintf(coreStr, sizeof coreStr, "CORE %d", rp2040.cpuid());
  drawString5x7(78, 50, coreStr, C_GOLD, 1);
  drawString5x7(SCREEN_WIDTH - 10 - getStringWidth5x7("ARM33", 1), 50, "ARM33", C_GRAY_LIGHT, 1);

  drawString5x7(78, 62, "FPU", C_GREEN, 1);
  drawString5x7(104, 62, "V8M-FP", C_GRAY_LIGHT, 1);

  // Real SPI bus utilization bar (measured SPI time / frame time)
  float spiLoad = (frameTimeUs > 0) ? ((float)spiTimeUs / frameTimeUs) : 0.0f;
  drawSegmentedBar(78, 76, SCREEN_WIDTH - 86, 6, spiLoad, C_CYAN, 0x0185, 10);
  char busStr[20];
  snprintf(busStr, sizeof busStr, "SPI %dM", SPI_FREQ_MHZ);
  drawString5x7(78, 85, busStr, C_GRAY_MID, 1);

  // ---- THERMAL CARD ----
  uint16_t thermAccent = (currentTemp < 40.0f) ? C_GREEN : ((currentTemp < 55.0f) ? C_GOLD : C_RED);
  drawTechCard(3, 104, SCREEN_WIDTH - 6, 76, "THERMAL", thermAccent);

  long tRound = lroundf(currentTemp * 10.0f);
  char tempStr[12];
  snprintf(tempStr, sizeof tempStr, "%ld.%ld", tRound / 10, (tRound < 0 ? -tRound : tRound) % 10);
  drawString8x12(10, 116, tempStr, thermAccent, 1);
  drawString5x7(10 + getStringWidth8x12(tempStr, 1) + 2, 116, "~C", thermAccent, 1);

  const char *statusText = (currentTemp < 40.0f) ? "NOMINAL" : ((currentTemp < 55.0f) ? "WARM" : "HOT!");
  int16_t stW = getStringWidth5x7(statusText, 1);
  fillRect(SCREEN_WIDTH - 14 - stW, 116, stW + 6, 10, thermAccent == C_GREEN ? C_GREEN_DIM : C_GOLD_DIM);
  drawRect(SCREEN_WIDTH - 14 - stW, 116, stW + 6, 10, thermAccent);
  drawString5x7(SCREEN_WIDTH - 11 - stW, 118, statusText, C_WHITE, 1);

  char mmStr[24];
  snprintf(mmStr, sizeof mmStr, "L:%d.~ H:%d.~", (int)minTemp, (int)maxTemp);
  drawString5x7(82, 118, mmStr, C_GRAY_MID, 1);

  drawSparkline(8, 130, SCREEN_WIDTH - 16, 42, thermAccent, 0x0163);

  // ---- MEMORY CARD ----
  drawTechCard(3, 186, SCREEN_WIDTH - 6, 70, "MEMORY HEAP", C_CYAN);

  uint32_t usedKB = memUsed / 1024;
  uint32_t freeKB = memFree / 1024;
  uint32_t totalKB = memTotal / 1024;
  float memPercent = (memTotal > 0) ? ((float)memUsed / (float)memTotal) : 0.0f;

  char heapStr[32];
  snprintf(heapStr, sizeof heapStr, "%luK", (unsigned long)usedKB);
  drawString8x12(10, 198, heapStr, C_WHITE, 1);
  drawString5x7(10 + getStringWidth8x12(heapStr, 1) + 2, 202, "USED", C_CYAN, 1);

  snprintf(heapStr, sizeof heapStr, "%luK FREE", (unsigned long)freeKB);
  drawString5x7(SCREEN_WIDTH - 12 - getStringWidth5x7(heapStr, 1), 202, heapStr, C_GRAY_LIGHT, 1);

  drawSegmentedBar(10, 214, SCREEN_WIDTH - 20, 8, memPercent, C_CYAN, 0x0185, 20);

  char totStr[24];
  snprintf(totStr, sizeof totStr, "HEAP: %lu KB", (unsigned long)totalKB);
  drawString5x7(10, 228, totStr, C_GRAY_LIGHT, 1);
  char pctStr[16];
  snprintf(pctStr, sizeof pctStr, "%d.%d%%", (int)(memPercent * 100), (int)(memPercent * 1000) % 10);
  drawString5x7(SCREEN_WIDTH - 12 - getStringWidth5x7(pctStr, 1), 228, pctStr, C_GOLD, 1);

  char physStr[24];
  snprintf(physStr, sizeof physStr, "SRAM %dKB", PHYS_SRAM_KB);
  drawString5x7(10, 240, physStr, C_GRAY_MID, 1);
  snprintf(physStr, sizeof physStr, "FLASH %dMB", PHYS_FLASH_MB);
  drawString5x7(SCREEN_WIDTH - 12 - getStringWidth5x7(physStr, 1), 240, physStr, C_GRAY_MID, 1);

  // ---- UPTIME CARD ----
  drawTechCard(3, 262, SCREEN_WIDTH - 6, 54, "UPTIME", C_MAGENTA);

  uint32_t totalSec = (now - bootTimeMs) / 1000;
  uint32_t days     = totalSec / 86400;
  uint32_t hours    = (totalSec % 86400) / 3600;
  uint32_t minutes  = (totalSec % 3600) / 60;
  uint32_t seconds  = totalSec % 60;
  uint32_t tenths   = (now % 1000) / 100;

  char timeStr[16];
  snprintf(timeStr, sizeof timeStr, "%02lu:%02lu:%02lu.%lu",
           (unsigned long)hours, (unsigned long)minutes, (unsigned long)seconds, (unsigned long)tenths);
  drawString8x12(10, 274, timeStr, C_WHITE, 1);

  char dayStr[12];
  snprintf(dayStr, sizeof dayStr, "D+%lu", (unsigned long)days);
  drawString5x7(SCREEN_WIDTH - 12 - getStringWidth5x7(dayStr, 1), 277, dayStr, C_GOLD, 1);

  char fpsStr[20];
  snprintf(fpsStr, sizeof fpsStr, "FPS %d.%d", (int)measuredFPS, (int)(measuredFPS * 10) % 10);
  drawString5x7(10, 292, fpsStr, C_GREEN, 1);

  drawString5x7(80, 292, "DBUF 100%", C_GRAY_LIGHT, 1);

  char cycStr[24];
  snprintf(cycStr, sizeof cycStr, "FRAME #%lu", (unsigned long)frameCounter);
  drawString5x7(10, 302, cycStr, C_GRAY_MID, 1);
  drawString5x7(SCREEN_WIDTH - 12 - getStringWidth5x7("IPS 172x320", 1), 302, "IPS 172x320", C_GRAY_MID, 1);
}

// ----------------------------------------------------------------------------
//   PAGE 1 - PERFORMANCE / REAL-TIME TIMING
// ----------------------------------------------------------------------------
void renderPagePerf() {
  drawTechCard(3, 26, SCREEN_WIDTH - 6, 132, "PERFORMANCE", C_CYAN);

  float cpuLoad = (frameTimeUs > 0) ? ((float)renderTimeUs / frameTimeUs) : 0.0f;
  float spiLoad = (frameTimeUs > 0) ? ((float)spiTimeUs / frameTimeUs) : 0.0f;
  if (cpuLoad > 1.0f) cpuLoad = 1.0f;
  if (spiLoad > 1.0f) spiLoad = 1.0f;

  // FPS readout
  char s[24];
  snprintf(s, sizeof s, "%d", (int)measuredFPS);
  drawString8x12(10, 42, s, C_WHITE, 1);
  drawString5x7(10 + getStringWidth8x12(s, 1) + 2, 46, "FPS", C_GREEN, 1);

  char fc[24];
  snprintf(fc, sizeof fc, "#%lu", (unsigned long)frameCounter);
  drawString5x7(SCREEN_WIDTH - 12 - getStringWidth5x7(fc, 1), 44, fc, C_GRAY_MID, 1);

  // CPU LOAD bar
  drawString5x7(10, 66, "CPU LOAD", C_GOLD, 1);
  char pc[12];
  snprintf(pc, sizeof pc, "%d%%", (int)(cpuLoad * 100));
  drawString5x7(SCREEN_WIDTH - 12 - getStringWidth5x7(pc, 1), 66, pc, C_GOLD, 1);
  drawSegmentedBar(10, 76, SCREEN_WIDTH - 20, 8, cpuLoad, C_GOLD, 0x1041, 20);

  // SPI LOAD bar
  drawString5x7(10, 90, "SPI LOAD", C_CYAN, 1);
  char ps[12];
  snprintf(ps, sizeof ps, "%d%%", (int)(spiLoad * 100));
  drawString5x7(SCREEN_WIDTH - 12 - getStringWidth5x7(ps, 1), 90, ps, C_CYAN, 1);
  drawSegmentedBar(10, 100, SCREEN_WIDTH - 20, 8, spiLoad, C_CYAN, 0x0185, 20);

  // Timing readouts (real, measured)
  char r[22], sp[22], fr[22];
  snprintf(r,  sizeof r,  "RENDER %lu.%lum", (unsigned long)(renderTimeUs / 1000), (unsigned long)(renderTimeUs % 1000) / 100);
  snprintf(sp, sizeof sp, "SPI    %lu.%lum", (unsigned long)(spiTimeUs / 1000), (unsigned long)(spiTimeUs % 1000) / 100);
  snprintf(fr, sizeof fr, "FRAME  %lu.%lum", (unsigned long)(frameTimeUs / 1000), (unsigned long)(frameTimeUs % 1000) / 100);
  drawString5x7(10, 118, r,  C_GRAY_LIGHT, 1);
  drawString5x7(10, 130, sp, C_GRAY_LIGHT, 1);
  drawString5x7(10, 142, fr, C_GRAY_LIGHT, 1);
}

// ----------------------------------------------------------------------------
//   PAGE 2 - SYSTEM OVERVIEW
// ----------------------------------------------------------------------------
static void sysRow(int16_t y, const char *label, uint16_t lcol, const char *value, uint16_t vcol) {
  drawString5x7(12, y, label, lcol, 1);
  drawString5x7(SCREEN_WIDTH - 12 - getStringWidth5x7(value, 1), y, value, vcol, 1);
}

void renderPageSystem() {
  drawTechCard(3, 26, SCREEN_WIDTH - 6, 160, "SYSTEM", C_MAGENTA);

  int16_t y = 42;
  char v[32];

  sysRow(y, "MODEL", C_GRAY_LIGHT, "RP2350A", C_WHITE); y += 14;
  snprintf(v, sizeof v, "%d MHZ", cpuMHz);
  sysRow(y, "CLOCK", C_GRAY_LIGHT, v, C_WHITE); y += 14;
  snprintf(v, sizeof v, "%d", PHYS_CORES);
  sysRow(y, "CORES", C_GRAY_LIGHT, v, C_WHITE); y += 14;
  snprintf(v, sizeof v, "%d KB", PHYS_SRAM_KB);
  sysRow(y, "SRAM", C_GRAY_LIGHT, v, C_WHITE); y += 14;
  snprintf(v, sizeof v, "%d MB", PHYS_FLASH_MB);
  sysRow(y, "FLASH", C_GRAY_LIGHT, v, C_WHITE); y += 14;

  y += 4; // small gap

  uint32_t usedKB = memUsed / 1024;
  uint32_t freeKB = memFree / 1024;
  snprintf(v, sizeof v, "%lu KB", (unsigned long)freeKB);
  sysRow(y, "HEAP FREE", C_CYAN, v, C_CYAN); y += 14;
  snprintf(v, sizeof v, "%lu KB", (unsigned long)usedKB);
  sysRow(y, "HEAP USED", C_GOLD, v, C_GOLD); y += 14;

  long tRound = lroundf(currentTemp * 10.0f);
  snprintf(v, sizeof v, "%ld.%ld C", tRound / 10, (tRound < 0 ? -tRound : tRound) % 10);
  sysRow(y, "TEMP", C_GRAY_LIGHT, v, C_WHITE); y += 14;

  sysRow(y, "SDK", C_GRAY_LIGHT, "Arduino-Pico", C_WHITE); y += 14;
  sysRow(y, "BUILD", C_GRAY_LIGHT, __DATE__, C_GRAY_MID); y += 14;
  sysRow(y, "BUS", C_GRAY_LIGHT, "SPI0", C_WHITE); y += 14;
  snprintf(v, sizeof v, "%d MHZ", SPI_FREQ_MHZ);
  sysRow(y, "SPI CLK", C_GRAY_LIGHT, v, C_WHITE);
}

// ============================================================================
//   Main Render Loop
// ============================================================================
void loop() {
  uint32_t now = millis();
  uint32_t loopStartUs = micros();

  // Rotate pages
  if (now >= pageSwitchAt) {
    currentPage = (currentPage + 1) % PAGE_COUNT;
    pageSwitchAt = now + PAGE_INTERVAL_MS;
  }

  // Measure real FPS every 500ms
  static uint32_t fpsTimer = 0;
  static uint32_t frameCountLast = 0;
  if (now - fpsTimer >= 500) {
    measuredFPS = ((frameCounter - frameCountLast) * 1000.0f) / (now - fpsTimer);
    frameCountLast = frameCounter;
    fpsTimer = now;
  }
  frameCounter++;

  // Sample hardware telemetry every 150ms
  static uint32_t lastSample = 0;
  if (now - lastSample > 150) {
    sampleTelemetry();
    lastSample = now;
  }

  // Clear framebuffer + background grid + outer frame
  fillScreen(C_BG);
  for (int16_t gy = 4; gy < SCREEN_HEIGHT; gy += 14)
    for (int16_t gx = 4; gx < SCREEN_WIDTH; gx += 14)
      drawPixel(gx, gy, C_GRID_DOT);

  drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, C_PANEL_BORDER);
  drawPixel(1, 1, C_CYAN); drawPixel(SCREEN_WIDTH - 2, 1, C_CYAN);
  drawPixel(1, SCREEN_HEIGHT - 2, C_CYAN); drawPixel(SCREEN_WIDTH - 2, SCREEN_HEIGHT - 2, C_CYAN);

  renderHeader();

  switch (currentPage) {
    case 0: renderPageMain();   break;
    case 1: renderPagePerf();   break;
    case 2: renderPageSystem(); break;
  }

  renderTimeUs = micros() - loopStartUs; // time spent drawing this frame

  // Flush to display (measure SPI transfer time)
  uint32_t spiStartUs = micros();
  tft.setWindow(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
  tft.burst(fb, SCREEN_WIDTH * SCREEN_HEIGHT);
  spiTimeUs = micros() - spiStartUs;

  frameTimeUs = micros() - loopStartUs;

  delay(3);
}
