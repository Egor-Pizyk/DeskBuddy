#include "window_screen.h"

#include <Arduino.h>

constexpr int FRAME = 8;
constexpr int SILL_Y = 204;  // below is the windowsill with the clock
constexpr int CENTER = LCD_SIZE / 2;

struct Rgb {
  float r, g, b;
};

static Rgb mix(Rgb a, Rgb b, float t) {
  return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

static void setColor(Canvas &canvas, int index, Rgb c) {
  canvas.setPaletteColor(index, (uint8_t)c.r, (uint8_t)c.g, (uint8_t)c.b);
}

static uint32_t noise(uint32_t n) {  // constant "random" number for index n
  n = (n ^ 61) * 2654435761u;
  n ^= n >> 15;
  n *= 2246822519u;
  return n ^ n >> 13;
}

// How light it is: 0 night, 1 day. The transition takes 40 minutes before and after sunrise and sunset.
static float daylight(int minute, int sunrise, int sunset) {
  float fromEdge = min(minute - sunrise, sunset - minute);
  return constrain((fromEdge + 40) / 80, 0.0f, 1.0f);
}

static void drawSky(Canvas &canvas, float light, float glow, float gray) {
  Rgb top = mix({4, 7, 26}, {45, 125, 225}, light);
  Rgb bottom = mix({18, 24, 60}, {165, 215, 250}, light);
  top = mix(top, {95, 60, 120}, glow * 0.6f);
  bottom = mix(bottom, {255, 135, 70}, glow);
  Rgb cloudy = mix({14, 17, 26}, {135, 148, 160}, light);
  top = mix(top, cloudy, gray);
  bottom = mix(bottom, cloudy, gray * 0.85f);
  for (int i = 0; i < SKY_COLORS; i++) {
    setColor(canvas, PALETTE_SKY + i, mix(top, bottom, (float)i / (SKY_COLORS - 1)));
  }
  for (int y = 0; y < SILL_Y; y++) {
    canvas.drawFastHLine(0, y, LCD_SIZE, PALETTE_SKY + y * (SKY_COLORS - 1) / SILL_Y);
  }
}

static void drawStars(Canvas &canvas, uint32_t now) {
  for (int i = 0; i < 45; i++) {
    uint32_t n = noise(i);
    if (noise(i + now / 400) % 12 == 0) continue;  // flicker
    canvas.fillRect(n % LCD_SIZE, (n >> 10) % 140, 1 + i % 2, 1 + i % 2, COLOR_WHITE);
  }
}

// progress: share of the path across the sky from rise to set.
static void drawSunOrMoon(Canvas &canvas, bool sun, float progress) {
  int x = 25 + 190 * progress;
  int y = 150 - 110 * sinf(progress * PI);
  if (sun) {
    canvas.fillCircle(x, y, 17, COLOR_SUN);
  } else {
    canvas.fillCircle(x, y, 14, COLOR_MOON);
    canvas.fillCircle(x + 4, y - 3, 3, COLOR_CLOUD);
    canvas.fillCircle(x - 5, y + 4, 2, COLOR_CLOUD);
  }
}

static void drawClouds(Canvas &canvas, int count, uint32_t now) {
  for (int i = 0; i < count; i++) {
    int x = (int)((now / (70 + i * 25) + i * 97) % (LCD_SIZE + 110)) - 55;
    drawCloud(canvas, x, 42 + i * 29 % 70, COLOR_WINDOW_CLOUD);
  }
}

static void drawCity(Canvas &canvas, bool dark) {
  static const uint8_t WIDTHS[] = {34, 26, 40, 22, 36, 30, 28, 34};
  static const uint8_t HEIGHTS[] = {42, 70, 34, 58, 48, 80, 38, 54};
  int x = 0;
  for (int i = 0; i < 8; i++) {
    int top = SILL_Y - HEIGHTS[i];
    canvas.fillRect(x, top, WIDTHS[i] - 1, HEIGHTS[i], COLOR_BUILDING);
    for (int wy = top + 6; dark && wy < SILL_Y - 6; wy += 10) {
      for (int wx = x + 5; wx < x + WIDTHS[i] - 7; wx += 8) {
        if (noise(wx * 31 + wy) % 3 == 0) canvas.fillRect(wx, wy, 4, 5, COLOR_SUN);
      }
    }
    x += WIDTHS[i];
  }
}

static void drawRain(Canvas &canvas, int drops, uint32_t now) {
  for (int i = 0; i < drops; i++) {
    uint32_t n = noise(i + 500);
    int y = (now / 2 + n) % (SILL_Y + 20) - 20;
    int x = (n >> 12) % (LCD_SIZE + 20) - y / 12;
    canvas.drawLine(x, y, x - 2, y + 13, COLOR_RAIN);
    canvas.drawLine(x + 1, y, x - 1, y + 13, COLOR_RAIN);
  }
}

static void drawSnow(Canvas &canvas, uint32_t now) {
  for (int i = 0; i < 55; i++) {
    uint32_t n = noise(i + 900);
    int y = (now / (18 + n % 14) + (n >> 8)) % SILL_Y;
    int x = (n >> 16) % LCD_SIZE + 7 * sinf(now * 0.001f + i);
    canvas.fillCircle(x, y, 1 + i % 3, COLOR_WHITE);
  }
}

static void drawFrame(Canvas &canvas, const DayData &data) {
  canvas.fillRect(0, 0, LCD_SIZE, FRAME, COLOR_FRAME);
  canvas.fillRect(0, 0, FRAME, LCD_SIZE, COLOR_FRAME);
  canvas.fillRect(LCD_SIZE - FRAME, 0, FRAME, LCD_SIZE, COLOR_FRAME);
  canvas.fillRect(CENTER - 3, 0, 6, SILL_Y, COLOR_FRAME);
  canvas.fillRect(0, SILL_Y, LCD_SIZE, LCD_SIZE - SILL_Y, COLOR_FRAME);
  canvas.drawFastHLine(0, SILL_Y, LCD_SIZE, COLOR_WHITE);

  char text[24];
  int length = snprintf(text, sizeof(text), "%02d:%02d", data.time.tm_hour, data.time.tm_min);
  if (data.weather.valid) {
    snprintf(text + length, sizeof(text) - length, "   %d C", (int)lroundf(data.weather.temperature));
  }
  canvas.setFont(&fonts::Font4);
  canvas.setTextSize(1);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setTextColor(COLOR_BG);
  canvas.drawString(text, CENTER, (SILL_Y + LCD_SIZE) / 2 + 2);
}

void windowDraw(Canvas &canvas, const DayData &data, uint32_t now) {
  if (!data.timeValid) {
    canvas.fillScreen(COLOR_BG);
    canvas.setFont(&fonts::Font4);
    canvas.setTextSize(1);
    canvas.setTextDatum(textdatum_t::middle_center);
    canvas.setTextColor(COLOR_DIM);
    canvas.drawString(data.online ? "Getting time..." : "No Wi-Fi", CENTER, CENTER);
    return;
  }

  int minute = data.time.tm_hour * 60 + data.time.tm_min;
  int sunrise = data.weather.valid ? data.weather.sunrise : DEFAULT_SUNRISE_MIN;
  int sunset = data.weather.valid ? data.weather.sunset : DEFAULT_SUNSET_MIN;
  WeatherKind kind = data.weather.valid ? weatherKind(data.weather.code) : SKY_CLEAR;

  bool sunUp = minute >= sunrise && minute < sunset;
  float light = daylight(minute, sunrise, sunset);
  float glow = max(0.0f, 1 - min(abs(minute - sunrise), abs(minute - sunset)) / 55.0f);
  float gray = kind == SKY_CLEAR ? 0 : kind == SKY_PARTLY ? 0.2f : 0.85f;
  bool flash = kind == SKY_STORM && now % 5000 < 120;  // lightning
  if (flash) light = 1;

  Rgb cloud = mix({45, 52, 70}, {235, 240, 245}, light);
  if (gray > 0.5f) cloud = mix(cloud, {90, 100, 112}, 0.5f);
  setColor(canvas, COLOR_WINDOW_CLOUD, cloud);
  setColor(canvas, COLOR_BUILDING, mix({9, 11, 20}, {70, 84, 105}, light));

  drawSky(canvas, light, glow * (1 - gray), gray);
  if (gray < 0.5f) {
    if (light < 0.4f) drawStars(canvas, now);
    int dayLength = sunset - sunrise;
    float progress = sunUp ? (float)(minute - sunrise) / dayLength
                           : (float)((minute - sunset + 1440) % 1440) / (1440 - dayLength);
    drawSunOrMoon(canvas, sunUp, progress);
  }
  if (kind == SKY_FOG) {
    for (int i = 0; i < 6; i++) {
      int x = 20 * sinf(now * 0.0004f + i);
      canvas.fillRoundRect(x - 20 + i % 2 * 40, 40 + i * 26, 200, 9, 4, COLOR_WINDOW_CLOUD);
    }
  } else if (kind != SKY_CLEAR) {
    drawClouds(canvas, kind == SKY_PARTLY ? 2 : 5, now);
  }
  drawCity(canvas, light < 0.5f && !flash);
  if (kind == SKY_RAIN) drawRain(canvas, 45, now);
  if (kind == SKY_STORM) drawRain(canvas, 70, now);
  if (kind == SKY_SNOW) drawSnow(canvas, now);
  drawFrame(canvas, data);
}
