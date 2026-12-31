#include "power_sleep.h"

#include <Arduino.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

#include "battery_adc.h"
#include "calibration.h"
#include "motion.h"
#include "mpu.h"

RTC_DATA_ATTR static bool sleptForBattery = false;  // переживает глубокий сон

static const int HELD_PINS[] = {PIN_LCD_BLK, PIN_LCD_RST, PIN_MPU_INT, PIN_BUTTON_A, PIN_BUTTON_B};

static void enterSleep() {
  mpuWatchForMotion();
  // INT активен высоким уровнем, кнопки низким. Подтяжки ESP-IDF включит сам.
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
  delay(50);  // первые измерения после настройки
  // Любое сомнение решаем в пользу пробуждения.
  return ok && mpuRead(accel) && loadCalibration(calibration) &&
         classifyPose(toScreenAxes(calibration, accel)) == SCREEN_DOWN;
}

void sleepCheckOnBoot() {
  // Отпускаем общую заморозку выводов, иначе I2C не заработает. Экран до решения
  // остаётся тёмным: BLK удерживается отдельно.
  gpio_deep_sleep_hold_dis();
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER && shouldKeepSleeping()) enterSleep();
  sleptForBattery = false;
  for (int pin : HELD_PINS) gpio_hold_dis((gpio_num_t)pin);
}

void sleepNow(Display &lcd, bool lowBattery) {
  Serial.println(lowBattery ? "Сон: аккумулятор разряжен" : "Сон: лежу экраном вниз");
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
  gpio_hold_en((gpio_num_t)PIN_LCD_RST);  // иначе экран может сброситься и проснуться
  enterSleep();
}

bool wokeFromSleep() { return esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_UNDEFINED; }
