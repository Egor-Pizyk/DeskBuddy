#include "face.h"

#include <Arduino.h>

#include "config.h"

constexpr int CENTER = LCD_SIZE / 2;
constexpr int EYE_DISTANCE = 47;  // from the screen centre to the eye centre
constexpr int EYE_Y = 98;
constexpr int MOUTH_Y = 168;
constexpr int LINE_RADIUS = 5;    // half of the line thickness
constexpr float EASE = 0.35f;     // share of the way to the target per frame

struct Shape {
  float eyeW, eyeH, eyeY;
  float mouthW, mouthCurve;  // curve above zero: a smile
  float mouthOpen;           // radius of the open mouth, 0: the mouth is a line
};

static const Shape SHAPES[] = {
    {46, 66, 0, 30, 15, 0},    // CALM
    {46, 40, 0, 40, 26, 0},    // HAPPY, eyes as arcs
    {62, 80, -8, 10, 0, 17},   // SURPRISED
    {34, 84, -6, 20, -10, 0},  // SCARED
    {46, 46, 0, 32, 0, 0},     // DIZZY, eyes as spirals
    {50, 64, 4, 22, -9, 0},    // TIRED, eyelids half closed
};
static const uint32_t DURATIONS[] = {0, HAPPY_MS, SURPRISED_MS, SCARED_MS, DIZZY_MS, 0};

static Expression mood = CALM;
static Expression expression = CALM;
static uint32_t expressionStart = 0;
static Shape shape = SHAPES[CALM];

static uint32_t blinkAt = 1500;
static uint32_t gazeAt = 1000;
static float gazeX = 0, gazeY = 0;
static float gazeTargetX = 0, gazeTargetY = 0;

static bool reached(uint32_t now, uint32_t moment) { return (int32_t)(now - moment) >= 0; }
static void ease(float &value, float target) { value += (target - value) * EASE; }

void faceSetMood(Expression m, uint32_t now) {
  if (m == mood) return;
  if (expression == mood) faceSet(m, now);
  mood = m;
}

void faceSet(Expression e, uint32_t now) {
  expression = e;
  expressionStart = now;
}

// 1: eye open, 0: closed.
static float eyeOpenness(uint32_t now) {
  if ((expression != CALM && expression != TIRED) || !reached(now, blinkAt)) return 1;
  uint32_t t = now - blinkAt;
  if (t >= BLINK_MS) {
    blinkAt = now + random(BLINK_PAUSE_MIN_MS, BLINK_PAUSE_MAX_MS);
    return 1;
  }
  return fabsf(2.0f * t / BLINK_MS - 1);
}

static void updateGaze(uint32_t now) {
  if (expression != CALM) {
    gazeTargetX = gazeTargetY = 0;
    gazeAt = now + GAZE_PAUSE_MIN_MS;
  } else if (reached(now, gazeAt)) {
    bool center = random(3) == 0;  // looks straight ahead every third time
    gazeTargetX = center ? 0 : random(-24, 25);
    gazeTargetY = center ? 0 : random(-12, 13);
    gazeAt = now + random(GAZE_PAUSE_MIN_MS, GAZE_PAUSE_MAX_MS);
  }
  ease(gazeX, gazeTargetX);
  ease(gazeY, gazeTargetY);
}

// Thick arc line. curve above zero: the ends are higher than the middle.
static void drawCurve(Canvas &canvas, float x, float y, float halfWidth, float curve, float wave,
                      float phase) {
  constexpr int STEPS = 48;
  for (int i = 0; i <= STEPS; i++) {
    float t = 2.0f * i / STEPS - 1;  // from -1 to 1
    float dy = curve * (0.5f - t * t) + wave * sinf(t * 7 + phase);
    canvas.fillCircle(lroundf(x + t * halfWidth), lroundf(y + dy), LINE_RADIUS, COLOR_FACE);
  }
}

static void drawSpiral(Canvas &canvas, float x, float y, float phase) {
  constexpr int STEPS = 110;
  for (int i = 0; i <= STEPS; i++) {
    float angle = i * 0.12f;
    float radius = 2 + 28.0f * i / STEPS;
    canvas.fillCircle(lroundf(x + radius * cosf(angle + phase)),
                      lroundf(y + radius * sinf(angle + phase)), 3, COLOR_FACE);
  }
}

static void drawEye(Canvas &canvas, float x, float y, float openness, uint32_t now) {
  if (expression == HAPPY) {
    drawCurve(canvas, x, y, 24, -26, 0, 0);
  } else if (expression == DIZZY) {
    drawSpiral(canvas, x, y, now * 0.008f);
  } else {
    int w = lroundf(shape.eyeW);
    int h = max(8L, lroundf(shape.eyeH * openness));
    canvas.fillRoundRect(lroundf(x - w / 2.0f), lroundf(y - h / 2.0f), w, h, min(w, h) / 2 - 1,
                         COLOR_FACE);
    if (expression == TIRED) {  // the upper eyelid covers more than half of the eye
      canvas.fillRect(lroundf(x - w / 2.0f), lroundf(y - h / 2.0f), w + 1, h * 11 / 20, COLOR_BG);
    }
  }
}

void faceDraw(Canvas &canvas, uint32_t now) {
  if (expression != mood && now - expressionStart >= DURATIONS[expression]) faceSet(mood, now);

  const Shape &target = SHAPES[expression];
  ease(shape.eyeW, target.eyeW);
  ease(shape.eyeH, target.eyeH);
  ease(shape.eyeY, target.eyeY);
  ease(shape.mouthW, target.mouthW);
  ease(shape.mouthCurve, target.mouthCurve);
  ease(shape.mouthOpen, target.mouthOpen);
  updateGaze(now);
  float openness = eyeOpenness(now);

  float x = CENTER + gazeX;
  float y = gazeY + 2 * sinf(now * 0.002f);  // slight "breathing"
  if (expression == SCARED) x += now / FRAME_MS % 2 ? 2 : -2;                  // trembles
  if (expression == HAPPY) y -= 6 * fabsf(sinf((now - expressionStart) * 0.008f));  // bounces
  if (expression == DIZZY) x += 6 * sinf(now * 0.005f);                        // sways

  canvas.fillScreen(COLOR_BG);
  drawEye(canvas, x - EYE_DISTANCE, y + EYE_Y + shape.eyeY, openness, now);
  drawEye(canvas, x + EYE_DISTANCE, y + EYE_Y + shape.eyeY, openness, now);

  float mouthX = CENTER + (x - CENTER) * 0.6f;
  float mouthY = MOUTH_Y + y * 0.6f;
  if (shape.mouthOpen > LINE_RADIUS) {
    int r = lroundf(shape.mouthOpen);
    canvas.fillEllipse(lroundf(mouthX), lroundf(mouthY), r * 4 / 5, r, COLOR_FACE);
    canvas.fillEllipse(lroundf(mouthX), lroundf(mouthY), r * 4 / 5 - 6, r - 6, COLOR_BG);
  } else {
    float wave = expression == DIZZY ? 5 : expression == SCARED ? 2 : 0;
    drawCurve(canvas, mouthX, mouthY, shape.mouthW, shape.mouthCurve, wave, now * 0.006f);
  }
}
