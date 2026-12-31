#include "claude_screen.h"

#include <Arduino.h>

#include "lamp.h"

constexpr int CENTER = LCD_SIZE / 2;

// Rainbow colour, hue from 0 to 1.
static void setHue(LampStyle &style, float hue) {
  uint8_t *channels[] = {&style.r, &style.g, &style.b};
  for (int i = 0; i < 3; i++) {
    float wave = 0.5f + 0.5f * cosf(2 * PI * (hue - i / 3.0f));
    *channels[i] = 25 + 230 * wave;
  }
}

static void drawLabel(Canvas &canvas, const char *symbol, const char *label, int color) {
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setTextColor(color);
  canvas.setFont(&fonts::FreeSansBold24pt7b);
  canvas.setTextSize(2);
  canvas.drawString(symbol, CENTER, 105);
  canvas.setTextSize(1);
  canvas.setFont(&fonts::FreeSansBold12pt7b);
  canvas.drawString(label, CENTER, 195);
}

void claudeDraw(Canvas &canvas, ClaudeState state, Vec3 up, uint32_t now) {
  LampStyle style = {40, 110, 255, 0.35f, 2.5f, 0.55f};  // working: blue
  float pulse = 0.5f + 0.5f * sinf(now * 0.005f);
  if (state == CLAUDE_IDLE) {
    style.background = 0.12f;
    style.speed = 1;
    setHue(style, now % LAMP_RAINBOW_MS / (float)LAMP_RAINBOW_MS);
  }
  if (state == CLAUDE_WAITING) style = {255, 170, 0, 0.35f + 0.6f * pulse, 1, 0.3f};
  if (state == CLAUDE_DONE) style = {30, 210, 90, 0.6f, 0.7f, 0.3f};
  if (state == CLAUDE_ERROR) style = {255, 35, 30, 0.6f, 1.5f, 0.15f};
  lampDraw(canvas, style, up);

  if (state == CLAUDE_WAITING) drawLabel(canvas, "?", "YOUR TURN", COLOR_BG);
  if (state == CLAUDE_ERROR) drawLabel(canvas, "!", "ERROR", COLOR_WHITE);
  if (state == CLAUDE_DONE) {
    drawLabel(canvas, "", "DONE", COLOR_BG);
    thickLine(canvas, 82, 108, 108, 134, 7, COLOR_BG);
    thickLine(canvas, 108, 134, 160, 78, 7, COLOR_BG);
  }
}
