// DeskBuddy: face, timer, clock with weather, Claude Code traffic light with a lamp, and window.
// Serial keys: a and b act as the buttons, c starts calibration,
// d acts as both buttons, f leaves 10 seconds on the timer,
// 1 fakes an 8 % charge, 2 a 100 % charge, 0 returns to the real one.
#include <Arduino.h>

#include "battery.h"
#include "battery_adc.h"
#include "button.h"
#include "button_pair.h"
#include "calibration.h"
#include "claude_screen.h"
#include "config.h"
#include "day_screen.h"
#include "display.h"
#include "face.h"
#include "focus_screen.h"
#include "focus_timer.h"
#include "motion.h"
#include "net.h"
#include "power_sleep.h"
#include "window_screen.h"

const char *GESTURE_NAMES[] = {"-", "KNOCK", "LIFT", "SHAKE"};
constexpr int LIGHT_PAGES = 2;  // traffic light and window
constexpr uint32_t FPS_LOG_MS = 5000;

Display lcd;
Canvas canvas(&lcd);
Button buttonA(PIN_BUTTON_A);
Button buttonB(PIN_BUTTON_B);
ButtonPair buttons;
Pose face = FACE_1;  // the face the cube last stood on, which is also the mode
FocusTimer focus;
RTC_DATA_ATTR uint32_t focusLeftMs = 0;  // survives deep sleep
uint32_t lastActivity = 0;             // last motion or press

BatteryMonitor battery;
uint32_t batteryMv = 0;
uint32_t fakeBatteryMv = 0;  // for testing with keys 1 and 2, 0: real measurement
bool batteryShown = false;   // shown with both buttons
uint32_t batteryShownMs = 0;
uint32_t batteryFullMs = 0;

int dayPage = 0;
int lightPage = 0;

void calibrate() {
  Calibration calibration;
  if (runCalibration(lcd, buttonA, buttonB, calibration)) motionSetCalibration(calibration);
  buttons = ButtonPair();
  GestureEvent ignored;
  while (motionNextGesture(ignored)) {}  // gestures during calibration are not needed
  lcd.setRotation(rotationForFace(face));
}

void updateFace(uint32_t now) {
  static Pose lastPose = POSE_NONE;
  static uint32_t poseMs = 0;
  Pose pose = motionState().pose;
  if (pose != lastPose) {
    lastPose = pose;
    poseMs = lastActivity = now;
  }
  if (pose == SCREEN_DOWN && now - poseMs >= SLEEP_FACE_DOWN_MS && now >= SLEEP_MIN_AWAKE_MS) {
    focusLeftMs = focus.leftMs;
    sleepNow(lcd, false);
  }
  focus.setOnFace(pose == FACE_2, now);
  if (!isFace(pose) || pose == face) return;
  face = pose;
  lcd.setRotation(rotationForFace(face));
  Serial.printf("Mode %d\n", face - FACE_1 + 1);
}

void updateGestures(uint32_t now) {
  GestureEvent event;
  while (motionNextGesture(event)) {
    lastActivity = now;
    Serial.printf("Gesture: %s, peak %.2f g\n", GESTURE_NAMES[event.gesture], event.peak);
    if (face != FACE_1) continue;
    if (event.gesture == KNOCK) faceSet(SURPRISED, now);
    if (event.gesture == LIFT) faceSet(SCARED, now);
    if (event.gesture == SHAKE) faceSet(DIZZY, now);
  }
}

void updateBattery(uint32_t now) {
  static uint32_t last = 0;
  if (now - last >= BATTERY_PERIOD_MS || last == 0) {
    last = now;
    batteryMv = fakeBatteryMv ? fakeBatteryMv : readBatteryMv();
    if (battery.update(batteryMv)) {
      Serial.printf("Battery: %u mV, %d %%\n", (unsigned)batteryMv, battery.percent);
      if (battery.state == BATTERY_FULL) batteryFullMs = now;
    }
  }
  if (battery.critical() && now >= SLEEP_MIN_AWAKE_MS) {
    focusLeftMs = focus.leftMs;
    sleepNow(lcd, true);
  }
  bool joy = battery.state == BATTERY_FULL && now - batteryFullMs < BATTERY_JOY_MS;
  faceSetMood(battery.state == BATTERY_LOW ? TIRED : joy ? HAPPY : CALM, now);
}

// Line with a battery icon below the face.
void drawBattery(const char *text, int percent, int color) {
  const int y = 209, w = 44, h = 22, gap = 10;
  canvas.setFont(&fonts::Font4);
  canvas.setTextSize(1);
  int x = (LCD_SIZE - w - 4 - gap - canvas.textWidth(text)) / 2;
  canvas.drawRoundRect(x, y, w, h, 5, color);
  canvas.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 4, color);
  canvas.fillRect(x + w, y + 7, 4, h - 14, color);
  int fill = (w - 8) * percent / 100;
  if (percent > 0) canvas.fillRect(x + 4, y + 4, max(fill, 3), h - 8, color);
  canvas.setTextDatum(textdatum_t::middle_left);
  canvas.setTextColor(color);
  canvas.drawString(text, x + w + 4 + gap, y + h / 2 + 2);
}

void drawFaceBattery(uint32_t now) {
  if (batteryShown && now - batteryShownMs >= BATTERY_SHOW_MS) batteryShown = false;
  char text[16];
  snprintf(text, sizeof(text), "%d%%", battery.percent);
  bool low = battery.state == BATTERY_LOW, full = battery.state == BATTERY_FULL;
  if (batteryShown) {
    if (battery.state == BATTERY_NONE) drawBattery("No battery", 0, COLOR_DIM);
    else drawBattery(text, battery.percent, low ? COLOR_RED : full ? COLOR_GREEN : COLOR_FACE);
  } else if (low) {
    drawBattery(now / 1500 % 2 ? text : "Charge me", battery.percent, COLOR_RED);
  } else if (full) {
    drawBattery("Full", 100, COLOR_GREEN);
  }
}

DayData dayData() {
  DayData data;
  data.online = netConnected();
  data.timeValid = timeIsValid();
  time_t t = time(nullptr);
  localtime_r(&t, &data.time);
  data.weather = netWeather();
  return data;
}

void drawOta(int percent) {
  canvas.fillScreen(COLOR_BG);
  canvas.setFont(&fonts::Font4);
  canvas.setTextSize(1);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setTextColor(COLOR_FACE);
  canvas.drawString("UPDATE", 120, 90);
  canvas.drawRoundRect(30, 120, 180, 20, 8, COLOR_DIM);
  if (percent > 9) canvas.fillRoundRect(33, 123, 174 * percent / 100, 14, 6, COLOR_FACE);
  canvas.pushSprite(0, 0);
}

// A hung sensor recovers only after a power cycle, software cannot fix it.
void drawSensorWarning(uint32_t now) {
  static uint32_t lastOk = 0;
  if (motionState().sensorOk) lastOk = now;
  if (now - lastOk < MPU_WARNING_MS) return;
  canvas.fillRect(0, 206, LCD_SIZE, 34, COLOR_SUN);
  canvas.setFont(&fonts::Font2);
  canvas.setTextSize(1);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setTextColor(COLOR_BG);
  canvas.drawString("Sensor error: turn power off and on", 120, 223);
}

// Progress bar while both buttons are held: shows that calibration is about to start.
void drawHoldProgress(float progress) {
  if (progress <= 0) return;
  canvas.fillRect(0, 80, LCD_SIZE, 80, COLOR_BG);
  canvas.setFont(&fonts::Font4);
  canvas.setTextSize(1);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setTextColor(COLOR_WHITE);
  canvas.drawString("Hold to calibrate", 120, 105);
  canvas.drawRoundRect(30, 128, 180, 18, 8, COLOR_DIM);
  canvas.fillRoundRect(33, 131, 174 * progress, 12, 5, COLOR_FACE);
}

void drawFrame(uint32_t now) {
  if (face == FACE_1) {
    faceDraw(canvas, now);
    drawFaceBattery(now);
  } else if (face == FACE_2) {
    focusDraw(canvas, focus, now);
  } else if (face == FACE_3) {
    dayDraw(canvas, dayPage, dayData());
  } else if (lightPage == 0) {
    claudeDraw(canvas, netClaudeState(), toImageAxes(face, motionState().screen), now);
  } else {
    windowDraw(canvas, dayData(), now);
  }
  drawSensorWarning(now);
  drawHoldProgress(buttons.longProgress(now));
  canvas.pushSprite(0, 0);
}

// Things that must not be missed: a reply for Claude Code and the end of the timer.
bool needsAttention() {
  if (face == FACE_2) return focus.finished;
  return face == FACE_4 && lightPage == 0 && netClaudeState() == CLAUDE_WAITING;
}

void updateBrightness(bool idle) {
  static int shown = -1;
  int target = idle ? BRIGHTNESS_IDLE : BRIGHTNESS_ACTIVE;
  if (shown < 0) shown = target;
  if (shown < target) shown = min(shown + 12, target);  // smoothly
  if (shown > target) shown = max(shown - 3, target);
  lcd.setBrightness(shown);
}

uint32_t framePeriod(bool idle) {
  bool still = (face == FACE_2 && !focus.finished) || face == FACE_3;
  if (still) return FRAME_STATIC_MS;
  return idle ? FRAME_IDLE_MS : FRAME_MS;
}

void logFps(uint32_t now, uint32_t frameUs) {
  static uint32_t start = now, frames = 0, longestUs = 0;
  frames++;
  longestUs = max(longestUs, frameUs);
  if (now - start < FPS_LOG_MS) return;
  Serial.printf("%.1f fps, longest frame %.1f ms, free %u KB, battery %u mV\n",
                frames * 1000.0f / (now - start), longestUs / 1000.0f,
                (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)batteryMv);
  start = now;
  frames = longestUs = 0;
}

void setup() {
  Serial.begin(115200);
  // Do not set 0: in core 2.0.17 the retry counter goes below zero and output hangs
  // if USB is connected but nobody reads the port.
  Serial.setTxTimeoutMs(1);
  sleepCheckOnBoot();
  if (!wokeFromSleep()) delay(1000);  // USB CDC needs time to connect
  if (wokeFromSleep() && focusLeftMs > 0) focus.leftMs = focusLeftMs;
  Serial.println("\nDeskBuddy. Keys: a, b act as buttons, d both, c calibration, f 10 seconds, 0-2 battery");

  buttonA.begin();
  buttonB.begin();
  lcd.init();
  lcd.setFont(&fonts::Font4);
  lcd.setBrightness(BRIGHTNESS_ACTIVE);
  if (!createCanvas(canvas)) Serial.println("Not enough memory for the sprite!");
  Serial.printf("Sensor: %s\n", motionBegin() ? "ok" : "error");

  netBegin(drawOta);
  Calibration calibration;
  if (loadCalibration(calibration)) {
    motionSetCalibration(calibration);
  } else {
    Serial.println("No calibration.");
    calibrate();
  }
}

void loop() {
  static uint32_t lastFrame = 0;
  uint32_t now = millis();

  int key = Serial.available() ? Serial.read() : -1;
  if (key == 'c') {
    calibrate();
    return;
  }
  buttonA.pressed();  // update the down state
  buttonB.pressed();
  Press press = buttons.update(buttonA.down, buttonB.down, now);
  if (press == PRESS_BOTH_LONG) {
    calibrate();
    return;
  }
  bool pressedA = press == PRESS_A || key == 'a';
  bool pressedB = press == PRESS_B || key == 'b';
  bool pressedBoth = press == PRESS_BOTH || key == 'd';
  if (key == '0') fakeBatteryMv = 0;
  if (key == '1') fakeBatteryMv = 3660;
  if (key == '2') fakeBatteryMv = 4200;
  if (key >= '0' && key <= '2') battery = BatteryMonitor();  // without the long smoothing
  if (pressedA) Serial.println("A");
  if (pressedB) Serial.println("B");
  if (pressedBoth) Serial.println("A+B");

  if (key >= 0 || press != PRESS_NONE || buttonA.down || buttonB.down) {
    lastActivity = now;
    lastFrame = 0;  // show the result of the press at once
  }

  netLoop();
  updateFace(now);
  updateGestures(now);
  updateBattery(now);
  if (face == FACE_1 && pressedA) faceSet(HAPPY, now);
  if (face == FACE_1 && pressedBoth) {
    batteryShown = true;
    batteryShownMs = now;
  }
  if (face == FACE_2) {
    if (pressedA) focus.toggle(now);
    if (pressedB) focus.reset();
    if (key == 'f' && !focus.finished) focus.leftMs = min(focus.leftMs, FOCUS_TEST_MS);
  }
  int turn = pressedB - pressedA;  // A: previous screen, B: next
  if (face == FACE_3) dayPage = (dayPage + turn + DAY_PAGES) % DAY_PAGES;
  if (face == FACE_4) lightPage = (lightPage + turn + LIGHT_PAGES) % LIGHT_PAGES;
  if (focus.update(now)) Serial.println("Timer: time is up");

  bool idle = now - lastActivity >= IDLE_AFTER_MS && !needsAttention();
  if (now - lastFrame >= framePeriod(idle)) {
    lastFrame = now;
    updateBrightness(idle);
    uint32_t startUs = micros();
    drawFrame(now);
    logFps(now, micros() - startUs);
  }
  delay(1);
}
