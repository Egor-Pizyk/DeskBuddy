// Battery charge from voltage. Pure logic, tests in test/test_battery.
#pragma once
#include <stdint.h>

#include "config.h"

enum BatteryState { BATTERY_NONE, BATTERY_NORMAL, BATTERY_LOW, BATTERY_FULL };

int batteryPercent(uint32_t mv);

struct BatteryMonitor {
  BatteryState state = BATTERY_NONE;
  int percent = 0;

  // Time to sleep so the battery is not drained too deeply.
  bool critical() const { return state != BATTERY_NONE && smoothMv < BATTERY_SLEEP_MV; }

  // Call once per BATTERY_PERIOD_MS. Returns true if state has changed.
  bool update(uint32_t mv);

 private:
  float smoothMv = 0;
};
