#pragma once
#include <Arduino.h>

#include "config.h"

inline uint32_t readBatteryMv() {
  uint32_t sum = 0;
  for (int i = 0; i < BATTERY_SAMPLES; i++) sum += analogReadMilliVolts(PIN_BATTERY);
  return sum * BATTERY_DIVIDER * BATTERY_CORRECTION / BATTERY_SAMPLES;
}
