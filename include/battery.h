// Заряд аккумулятора по напряжению. Чистая логика, тесты в test/test_battery.
#pragma once
#include <stdint.h>

#include "config.h"

enum BatteryState { BATTERY_NONE, BATTERY_NORMAL, BATTERY_LOW, BATTERY_FULL };

int batteryPercent(uint32_t mv);

struct BatteryMonitor {
  BatteryState state = BATTERY_NONE;
  int percent = 0;

  // Пора спать, чтобы не разрядить аккумулятор слишком глубоко.
  bool critical() const { return state != BATTERY_NONE && smoothMv < BATTERY_SLEEP_MV; }

  // Вызывать раз в BATTERY_PERIOD_MS. true, если state изменилось.
  bool update(uint32_t mv);

 private:
  float smoothMv = 0;
};
