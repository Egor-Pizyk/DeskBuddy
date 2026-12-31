// The heaviest screen: optimise for speed, not size.
#pragma GCC optimize("O2")
#include "lamp.h"

#include <Arduino.h>

constexpr int BALLS = 6;
constexpr int CELL = 4;  // the field is computed every 4 pixels and interpolated in between
constexpr int CELL_AREA_BITS = 4;  // CELL * CELL = 16
constexpr int NODES = LCD_SIZE / CELL + 1;
constexpr int LEVELS = 128;
constexpr int EDGE = 64;  // field value at the edge of a blob

struct Ball {
  float homeX, homeY, radius;
  float x, y, vx, vy;
};

static Ball balls[BALLS] = {
    {60, 70, 30, 60, 70, 0, 0},    {175, 60, 26, 175, 60, 0, 0},  {120, 125, 36, 120, 125, 0, 0},
    {55, 180, 24, 55, 180, 0, 0},  {185, 175, 32, 185, 175, 0, 0}, {120, 205, 22, 120, 205, 0, 0},
};

static void moveBalls(float speed, Vec3 up) {
  static float phase = 0;
  phase += 0.02f * speed;
  for (int i = 0; i < BALLS; i++) {
    Ball &b = balls[i];
    float targetX = b.homeX + 45 * sinf(phase * (0.5f + 0.13f * i) + i * 2);
    float targetY = b.homeY + 55 * cosf(phase * (0.4f + 0.11f * i) + i);
    // The liquid flows down, that is, against the "up" direction.
    b.vx += (targetX - b.x) * 0.006f - up.x * 1.6f;
    b.vy += (targetY - b.y) * 0.006f + (up.y - 1) * 1.6f;
    b.vx *= 0.93f;
    b.vy *= 0.93f;
    b.x += b.vx;
    b.y += b.vy;
    if (b.x < 10 || b.x > LCD_SIZE - 10) b.vx *= -0.6f;
    if (b.y < 10 || b.y > LCD_SIZE - 10) b.vy *= -0.6f;
    b.x = constrain(b.x, 10.0f, LCD_SIZE - 10.0f);
    b.y = constrain(b.y, 10.0f, LCD_SIZE - 10.0f);
  }
}

static void updatePalette(Canvas &canvas, const LampStyle &s) {
  const int color[3] = {s.r, s.g, s.b};
  for (int i = 0; i < LEVELS; i++) {
    int rgb[3];
    for (int c = 0; c < 3; c++) {
      float dark = color[c] * s.background * (0.6f + 0.4f * i / EDGE);
      float value;
      if (i < EDGE - 10) {
        value = dark;
      } else if (i < EDGE + 6) {  // blob edge
        value = dark + (color[c] - dark) * (i - EDGE + 10) / 16;
      } else {  // lighter towards the middle
        value = color[c] + (255 - color[c]) * s.highlight * (i - EDGE - 6) / (LEVELS - EDGE - 6);
      }
      rgb[c] = value;
    }
    canvas.setPaletteColor(PALETTE_LAMP + i, rgb[0], rgb[1], rgb[2]);
  }
}

// The ESP32-C3 has no floating-point unit, so this loop uses integers only.
static void computeRow(int y, int16_t *row) {
  int x[BALLS], dy2[BALLS], power[BALLS];
  for (int i = 0; i < BALLS; i++) {
    int dy = y - (int)balls[i].y;
    x[i] = balls[i].x;
    dy2[i] = dy * dy + 1;
    power[i] = balls[i].radius * balls[i].radius * EDGE;
  }
  for (int i = 0; i < NODES; i++) {
    int sum = 0;
    for (int k = 0; k < BALLS && sum < LEVELS; k++) {
      int dx = i * CELL - x[k];
      sum += power[k] / (dx * dx + dy2[k]);
    }
    row[i] = min(sum, LEVELS - 1);
  }
}

void lampDraw(Canvas &canvas, const LampStyle &style, Vec3 up) {
  moveBalls(style.speed, up);
  updatePalette(canvas, style);

  // Write straight to sprite memory: one byte per pixel, the colour index.
  uint8_t *out = (uint8_t *)canvas.getBuffer();
  int16_t rows[2][NODES];
  int16_t *top = rows[0], *bottom = rows[1];
  computeRow(0, top);
  for (int y = 0; y < LCD_SIZE; y += CELL) {
    computeRow(y + CELL, bottom);
    for (int line = 0; line < CELL; line++) {
      int left = top[0] * (CELL - line) + bottom[0] * line;
      for (int i = 1; i < NODES; i++) {
        int right = top[i] * (CELL - line) + bottom[i] * line;
        int value = left * CELL, stepX = right - left;
        for (int k = 0; k < CELL; k++) {
          *out++ = PALETTE_LAMP + (value >> CELL_AREA_BITS);
          value += stepX;
        }
        left = right;
      }
    }
    std::swap(top, bottom);
  }
}
