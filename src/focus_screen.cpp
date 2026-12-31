#include "focus_screen.h"

#include <Arduino.h>

constexpr int CENTER = LCD_SIZE / 2;
constexpr int RING_OUTER = 114;
constexpr int RING_INNER = 104;

// Expanding circles. For the first FOCUS_ALERT_MS the whole screen also flashes.
static void drawFinished(Canvas &canvas, uint32_t elapsed) {
  bool inverted = elapsed < FOCUS_ALERT_MS && elapsed / FOCUS_BLINK_MS % 2 == 0;
  int background = inverted ? COLOR_FACE : COLOR_BG;
  int foreground = inverted ? COLOR_BG : COLOR_FACE;
  canvas.fillScreen(background);
  for (int i = 0; i < 3; i++) {
    int radius = 50 + (elapsed / 15 + i * 40) % 120;
    for (int w = 0; w < 4; w++) canvas.drawCircle(CENTER, CENTER, radius + w, foreground);
  }
  canvas.fillCircle(CENTER, CENTER, 50, background);
  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(foreground);
  canvas.drawString("DONE", CENTER, CENTER);
}

void focusDraw(Canvas &canvas, const FocusTimer &timer, uint32_t now) {
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setTextSize(1);
  if (timer.finished) {
    drawFinished(canvas, now - timer.finishedAt);
    return;
  }

  canvas.fillScreen(COLOR_BG);
  // The ring shrinks clockwise, starting from the top.
  float gone = 360.0f * (FOCUS_MS - timer.leftMs) / FOCUS_MS;
  canvas.fillArc(CENTER, CENTER, RING_OUTER, RING_INNER, 0, 360, COLOR_DIM);
  canvas.fillArc(CENTER, CENTER, RING_OUTER, RING_INNER, 270 + gone, 630,
                 timer.running ? COLOR_FACE : COLOR_WHITE);

  uint32_t seconds = (timer.leftMs + 999) / 1000;  // 25:00 stays for a full second, 0:00 appears only at the end
  char text[8];
  snprintf(text, sizeof(text), "%02u:%02u", (unsigned)(seconds / 60), (unsigned)(seconds % 60));
  canvas.setFont(&fonts::Font7);
  canvas.setTextColor(timer.running ? COLOR_FACE : COLOR_WHITE);
  canvas.drawString(text, CENTER, CENTER - 8);

  canvas.setFont(&fonts::Font4);
  canvas.setTextColor(timer.running ? COLOR_DIM : COLOR_WHITE);
  const char *label = timer.running ? "FOCUS" : timer.leftMs == FOCUS_MS ? "READY" : "PAUSE";
  canvas.drawString(label, CENTER, CENTER + 48);
}
