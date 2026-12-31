// Display description for LovyanGFX.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#include "config.h"

// The whole frame is drawn into a palette sprite: 1 byte per pixel, 58 KB instead of 115.
// Sprite drawing functions take a colour index. Anti-aliased functions
// (drawWideLine, fillSmooth...) crash with a palette, do not use them.
using Canvas = lgfx::LGFX_Sprite;
enum Color {
  COLOR_BG, COLOR_FACE, COLOR_WHITE, COLOR_DIM, COLOR_SUN, COLOR_CLOUD, COLOR_RAIN, COLOR_MOON,
  COLOR_FRAME, COLOR_RED, COLOR_GREEN, COLOR_BUILDING, COLOR_WINDOW_CLOUD,  // the window changes the last two
};
constexpr int PALETTE_SKY = 32;  // sky gradient
constexpr int SKY_COLORS = 64;
constexpr int PALETTE_LAMP = 128;  // 128 lamp shades

inline bool createCanvas(Canvas &canvas) {
  canvas.setColorDepth(lgfx::palette_8bit);
  if (!canvas.createSprite(LCD_SIZE, LCD_SIZE)) return false;
  canvas.setPaletteColor(COLOR_BG, 0x05, 0x08, 0x0C);
  canvas.setPaletteColor(COLOR_FACE, 0x8F, 0xE3, 0xFF);
  canvas.setPaletteColor(COLOR_WHITE, 0xFF, 0xFF, 0xFF);
  canvas.setPaletteColor(COLOR_DIM, 0x5A, 0x86, 0x96);
  canvas.setPaletteColor(COLOR_SUN, 0xFF, 0xD1, 0x66);
  canvas.setPaletteColor(COLOR_CLOUD, 0x9F, 0xB3, 0xBF);
  canvas.setPaletteColor(COLOR_RAIN, 0x6D, 0xB3, 0xFF);
  canvas.setPaletteColor(COLOR_MOON, 0xEE, 0xEE, 0xDD);
  canvas.setPaletteColor(COLOR_FRAME, 0xC9, 0xB2, 0x93);
  canvas.setPaletteColor(COLOR_RED, 0xFF, 0x4D, 0x4D);
  canvas.setPaletteColor(COLOR_GREEN, 0x4D, 0xE0, 0x7A);
  return true;
}

inline void thickLine(Canvas &canvas, float x0, float y0, float x1, float y1, int radius, int color) {
  int steps = fabsf(x1 - x0) + fabsf(y1 - y0);
  for (int i = 0; i <= steps; i++) {
    float t = steps ? (float)i / steps : 0;
    canvas.fillCircle(lroundf(x0 + (x1 - x0) * t), lroundf(y0 + (y1 - y0) * t), radius, color);
  }
}

inline void drawCloud(Canvas &canvas, int x, int y, int color) {
  canvas.fillCircle(x - 22, y + 4, 15, color);
  canvas.fillCircle(x, y - 8, 21, color);
  canvas.fillCircle(x + 22, y + 3, 16, color);
  canvas.fillRoundRect(x - 36, y + 2, 74, 18, 9, color);
}

class Display : public lgfx::LGFX_Device {
  lgfx::Bus_SPI bus;
  lgfx::Panel_ST7789 panel;
  lgfx::Light_PWM light;

 public:
  Display() {
    auto b = bus.config();
    b.spi_host = SPI2_HOST;
    b.spi_mode = 3;  // without CS the display works only in mode 3
    b.freq_write = LCD_SPI_HZ;
    b.pin_sclk = PIN_LCD_SCK;
    b.pin_mosi = PIN_LCD_MOSI;
    b.pin_miso = -1;
    b.pin_dc = PIN_LCD_DC;
    bus.config(b);
    panel.setBus(&bus);

    auto p = panel.config();
    p.pin_cs = -1;
    p.pin_rst = PIN_LCD_RST;
    p.pin_busy = -1;
    p.panel_width = LCD_SIZE;
    p.panel_height = LCD_SIZE;
    p.memory_width = LCD_SIZE;
    p.memory_height = LCD_MEMORY_HEIGHT;
    p.offset_x = LCD_OFFSET_X;
    p.offset_y = LCD_OFFSET_Y;
    p.invert = LCD_INVERT;
    p.rgb_order = LCD_RGB_ORDER;
    p.readable = false;  // no MISO
    p.bus_shared = false;
    panel.config(p);

    if (LCD_HAS_BLK) {
      auto l = light.config();
      l.pin_bl = PIN_LCD_BLK;
      l.freq = LCD_BLK_PWM_HZ;
      l.pwm_channel = 0;  // the default is 7, but the C3 has only 6 channels
      light.config(l);
      panel.setLight(&light);
    }
    setPanel(&panel);
  }
};
