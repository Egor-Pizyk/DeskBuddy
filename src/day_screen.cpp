#include "day_screen.h"

#include <Arduino.h>

constexpr int CENTER = LCD_SIZE / 2;

static const char *DAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char *MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
static const char *SKY[] = {"Clear", "Partly cloudy", "Cloudy", "Fog", "Rain", "Snow", "Storm"};

static void text(Canvas &canvas, const char *s, int y, int color) {
  canvas.setFont(&fonts::Font4);
  canvas.setTextSize(1);
  canvas.setTextColor(color);
  canvas.drawString(s, CENTER, y);
}

static void drawClock(Canvas &canvas, const DayData &data) {
  char s[24] = "--:--";
  if (data.timeValid) snprintf(s, sizeof(s), "%02d:%02d", data.time.tm_hour, data.time.tm_min);
  canvas.setFont(&fonts::Font7);
  canvas.setTextSize(1.5f);
  canvas.setTextColor(COLOR_FACE);
  canvas.drawString(s, CENTER, 92);

  if (data.timeValid) {
    text(canvas, DAYS[data.time.tm_wday], 158, COLOR_WHITE);
    snprintf(s, sizeof(s), "%d %s", data.time.tm_mday, MONTHS[data.time.tm_mon]);
    text(canvas, s, 188, COLOR_DIM);
  } else {
    text(canvas, data.online ? "Getting time..." : "No Wi-Fi", 158, COLOR_DIM);
  }
}

static void drawSun(Canvas &canvas, int x, int y, int r) {
  canvas.fillCircle(x, y, r, COLOR_SUN);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    thickLine(canvas, x + cosf(a) * (r + 6), y + sinf(a) * (r + 6), x + cosf(a) * (r + 13),
              y + sinf(a) * (r + 13), 2, COLOR_SUN);
  }
}

static void drawSky(Canvas &canvas, WeatherKind kind) {
  const int x = CENTER, y = 52;
  if (kind == SKY_CLEAR) {
    drawSun(canvas, x, y, 21);
    return;
  }
  if (kind == SKY_FOG) {
    for (int i = 0; i < 4; i++) canvas.fillRoundRect(x - 38 + i % 2 * 10, y - 20 + i * 13, 66, 6, 3, COLOR_CLOUD);
    return;
  }
  if (kind == SKY_PARTLY) drawSun(canvas, x + 22, y - 12, 16);
  drawCloud(canvas, x, y, COLOR_CLOUD);
  for (int i = -1; i <= 1; i++) {
    int dx = x + i * 20;
    if (kind == SKY_RAIN) thickLine(canvas, dx + 3, y + 27, dx - 3, y + 39, 2, COLOR_RAIN);
    if (kind == SKY_SNOW) canvas.fillCircle(dx, y + 32 + abs(i) * 5, 4, COLOR_WHITE);
  }
  if (kind == SKY_STORM) {
    canvas.fillTriangle(x + 6, y + 18, x - 10, y + 34, x + 3, y + 34, COLOR_SUN);
    canvas.fillTriangle(x - 4, y + 48, x + 11, y + 30, x - 2, y + 30, COLOR_SUN);
  }
}

static void drawWeather(Canvas &canvas, const DayData &data) {
  if (!data.weather.valid) {
    text(canvas, "Weather", 100, COLOR_FACE);
    text(canvas, data.online ? "Loading..." : "No Wi-Fi", 135, COLOR_DIM);
    return;
  }
  WeatherKind kind = weatherKind(data.weather.code);
  drawSky(canvas, kind);

  char s[32];
  snprintf(s, sizeof(s), "%d", (int)lroundf(data.weather.temperature));
  canvas.setFont(&fonts::Font7);
  canvas.setTextSize(1);
  canvas.setTextColor(COLOR_FACE);
  canvas.drawString(s, CENTER, 134);
  int degreeX = CENTER + canvas.textWidth(s) / 2 + 9;  // the font has no degree sign
  canvas.drawCircle(degreeX, 114, 5, COLOR_FACE);
  canvas.drawCircle(degreeX, 114, 4, COLOR_FACE);

  text(canvas, SKY[kind], 182, COLOR_WHITE);
  snprintf(s, sizeof(s), "%d ... %d", (int)lroundf(data.weather.low), (int)lroundf(data.weather.high));
  text(canvas, s, 212, COLOR_DIM);
}

void dayDraw(Canvas &canvas, int page, const DayData &data) {
  canvas.fillScreen(COLOR_BG);
  canvas.setTextDatum(textdatum_t::middle_center);
  if (page == 0) drawClock(canvas, data);
  if (page == 1) drawWeather(canvas, data);
}
