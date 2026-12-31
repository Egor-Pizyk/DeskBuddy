#include "calibration.h"

#include <Preferences.h>

#include "config.h"
#include "motion.h"
#include "net.h"

static const char *NVS_NAMESPACE = "deskbuddy";
static const char *NVS_KEY = "calibration";

bool loadCalibration(Calibration &calibration) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) return false;
  bool ok = prefs.getBytesLength(NVS_KEY) == sizeof(calibration) &&
            prefs.getBytes(NVS_KEY, &calibration, sizeof(calibration)) == sizeof(calibration);
  prefs.end();
  return ok;
}

static bool saveCalibration(const Calibration &calibration) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return false;
  bool ok = prefs.putBytes(NVS_KEY, &calibration, sizeof(calibration)) == sizeof(calibration);
  prefs.end();
  return ok;
}

static void showText(Display &lcd, const char *line1, const char *line2, const char *line3 = "") {
  lcd.setRotation(0);
  lcd.setFont(&fonts::Font4);
  lcd.setTextSize(1);
  lcd.fillScreen(TFT_NAVY);
  lcd.setTextColor(TFT_WHITE);
  lcd.setTextDatum(textdatum_t::middle_center);
  lcd.drawString(line1, 120, 100);
  lcd.drawString(line2, 120, 140);
  lcd.drawString(line3, 120, 190);
}

static bool waitConfirm(Button &a, Button &b) {
  while (Serial.available()) Serial.read();
  for (uint32_t start = millis(); millis() - start < CALIB_TIMEOUT_MS; delay(5)) {
    netLoop();
    bool pressedA = a.pressed(), pressedB = b.pressed();
    if (pressedA || pressedB) return true;
    if (Serial.available()) {
      int c = Serial.read();
      if (c == '\r' || c == '\n') return true;
    }
  }
  return false;
}

// Average over CALIB_SAMPLE_MS. false if the cube was moved or the sensor does not respond.
static bool sampleStill(Vec3 &average) {
  delay(CALIB_SETTLE_MS);
  Vec3 sum = {0, 0, 0};
  Vec3 low = motionState().sensor;
  Vec3 high = low;
  int count = 0;
  for (uint32_t start = millis(); millis() - start < CALIB_SAMPLE_MS; delay(5)) {
    MotionState m = motionState();
    if (!m.sensorOk) return false;
    sum = sum + m.sensor;
    low = {min(low.x, m.sensor.x), min(low.y, m.sensor.y), min(low.z, m.sensor.z)};
    high = {max(high.x, m.sensor.x), max(high.y, m.sensor.y), max(high.z, m.sensor.z)};
    count++;
  }
  average = sum * (1.0f / count);
  Vec3 range = high - low;
  return max(range.x, max(range.y, range.z)) <= CALIB_MAX_RANGE_G;
}

static bool measureStep(Display &lcd, Button &a, Button &b, bool first, Vec3 &result) {
  for (;;) {
    if (first) {
      showText(lcd, "1/2 Stand cube", "arrow UP", "then press button");
      lcd.fillTriangle(120, 15, 90, 65, 150, 65, TFT_WHITE);
      Serial.println("\nCalibration 1/2: stand the cube so that the arrow points up. "
                     "This will be the face of mode 1. Press a button or Enter.");
    } else {
      showText(lcd, "2/2 Lay cube", "screen to ceiling", "then press button");
      Serial.println("Calibration 2/2: lay the cube with the screen to the ceiling. Press a button or Enter.");
    }
    if (!waitConfirm(a, b)) return false;
    showText(lcd, "Hold still...", "");
    if (sampleStill(result)) break;
    showText(lcd, "Cube moved,", "try again");
    Serial.println("The cube moved or the sensor does not respond, repeat the step.");
    delay(CALIB_MESSAGE_MS);
  }
  Serial.printf("Measured: X %+.2f Y %+.2f Z %+.2f g\n", result.x, result.y, result.z);
  return true;
}

bool runCalibration(Display &lcd, Button &a, Button &b, Calibration &result) {
  Vec3 up, out;
  for (;;) {
    if (!measureStep(lcd, a, b, true, up) || !measureStep(lcd, a, b, false, out)) {
      Serial.println("Calibration cancelled: no button was pressed.");
      return false;
    }
    if (makeCalibration(up, out, result)) break;
    showText(lcd, "Wrong position,", "start again");
    Serial.println("The measurements are not at a right angle, starting over.");
    delay(CALIB_MESSAGE_MS);
  }
  bool saved = saveCalibration(result);
  showText(lcd, saved ? "Calibrated" : "Save error", "");
  Serial.println(saved ? "Calibration saved." : "NVS write error!");
  delay(CALIB_MESSAGE_MS);
  return true;
}
