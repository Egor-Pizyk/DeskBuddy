#include "battery.h"

int batteryPercent(uint32_t mv) {
  const BatteryPoint *p = BATTERY_CURVE;
  if (mv <= p[0].mv) return 0;
  for (int i = 1; i < BATTERY_CURVE_SIZE; i++) {
    if (mv < p[i].mv) {
      return p[i - 1].percent +
             (int)(mv - p[i - 1].mv) * (p[i].percent - p[i - 1].percent) / (int)(p[i].mv - p[i - 1].mv);
    }
  }
  return 100;
}

bool BatteryMonitor::update(uint32_t mv) {
  BatteryState before = state;
  if (mv < BATTERY_ABSENT_MV) {
    state = BATTERY_NONE;
    percent = 0;
    return state != before;
  }
  if (state == BATTERY_NONE) {
    smoothMv = mv;
  } else {
    smoothMv += (mv - smoothMv) * BATTERY_SMOOTHING;
  }
  percent = batteryPercent((uint32_t)(smoothMv + 0.5f));

  // Leave LOW and FULL with a margin so the face does not flicker at the threshold.
  bool low = percent <= (state == BATTERY_LOW ? BATTERY_LOW_EXIT : BATTERY_LOW_PERCENT);
  bool full = percent >= (state == BATTERY_FULL ? BATTERY_FULL_EXIT : 100);
  state = low ? BATTERY_LOW : full ? BATTERY_FULL : BATTERY_NORMAL;
  return state != before;
}
