#include "power_sleep.h"

#include <Arduino.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

#include "battery_adc.h"
#include "calibration.h"
#include "motion.h"
#include "mpu.h"

RTC_DATA_ATTR static bool sleptForBattery = false;  // survives deep sleep

static const int HELD_PINS[] = {PIN_LCD_BLK, PIN_LCD_RST, PIN_MPU_INT, PIN_BUTTON_A, PIN_BUTTON_B};

static void enterSleep() {
  mpuWatchForMotion();
  // INT is active high, the buttons are active low. ESP-IDF enables the pull resistors itself.
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_MPU_INT, ESP_GPIO_WAKEUP_GPIO_HIGH);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_BUTTON_A | 1ULL << PIN_BUTTON_B, ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_sleep_enable_timer_wakeup(SLEEP_CHECK_S * 1000000ULL);
  gpio_deep_sleep_hold_en();
  esp_deep_sleep_start();
}

static bool shouldKeepSleeping() {
  if (sleptForBattery) {
    uint32_t mv = readBatteryMv();
    return mv >= BATTERY_ABSENT_MV && mv < BATTERY_WAKE_MV;
  }
  Calibration calibration;
  Vec3 accel;
  mpuBeginBus();
  bool ok = mpuSetup();
  delay(50);  // first samples after setup
  // Any doubt is resolved in favour of waking up.
  return ok && mpuRead(accel) && loadCalibration(calibration) &&
         classifyPose(toScreenAxes(calibration, accel)) == SCREEN_DOWN;
}

void sleepCheckOnBoot() {
  // Release the global pin hold, otherwise I2C will not work. Until the decision is made
  // the screen stays dark: BLK is held separately.
  gpio_deep_sleep_hold_dis();
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER && shouldKeepSleeping()) enterSleep();
  sleptForBattery = false;
  for (int pin : HELD_PINS) gpio_hold_dis((gpio_num_t)pin);
}

void sleepNow(Display &lcd, bool lowBattery) {
  Serial.println(lowBattery ? "Sleep: battery is low" : "Sleep: lying face down");
  sleptForBattery = lowBattery;
  motionStop();
  lcd.setBrightness(0);
  lcd.sleep();
  WiFi.mode(WIFI_OFF);
  if (LCD_HAS_BLK) {
    ledcDetachPin(PIN_LCD_BLK);
    pinMode(PIN_LCD_BLK, OUTPUT);
    digitalWrite(PIN_LCD_BLK, LOW);
    gpio_hold_en((gpio_num_t)PIN_LCD_BLK);
  }
  gpio_hold_en((gpio_num_t)PIN_LCD_RST);  // otherwise the display may reset and wake up
  enterSleep();
}

bool wokeFromSleep() { return esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_UNDEFINED; }
