// Tells a single button press from a short or long press of both. Tests in test/test_battery.
#pragma once
#include <stdint.h>

#include "config.h"

enum Press { PRESS_NONE, PRESS_A, PRESS_B, PRESS_BOTH, PRESS_BOTH_LONG };

struct ButtonPair {
  // aDown and bDown are already debounced. Reports each press once.
  Press update(bool aDown, bool bDown, uint32_t now) {
    if (!aDown && !bDown) {
      Press result = PRESS_NONE;
      if (both && now - start < BOTH_SHORT_MS) result = PRESS_BOTH;
      if (waiting) result = single;  // released before the wait for the second button ended
      waiting = both = held = false;
      return result;
    }
    if (!held) {
      held = waiting = true;
      single = aDown ? PRESS_A : PRESS_B;
      start = now;
    }
    if (waiting && aDown && bDown) {
      waiting = false;
      both = true;
    }
    if (both && !(aDown && bDown) && now - start >= BOTH_SHORT_MS) both = false;  // not held long enough
    if (both && now - start >= BOTH_LONG_MS) {
      both = false;
      return PRESS_BOTH_LONG;
    }
    if (waiting && now - start >= BOTH_WAIT_MS) {
      waiting = false;
      return single;
    }
    return PRESS_NONE;
  }

  // Progress towards a long press, 0..1. Zero while the press may still turn out to be short.
  float longProgress(uint32_t now) const {
    uint32_t held = now - start;
    return both && held >= BOTH_SHORT_MS ? (float)held / BOTH_LONG_MS : 0;
  }

 private:
  bool held = false;     // at least one button is down
  bool waiting = false;  // waiting to see if the second button follows
  bool both = false;
  Press single = PRESS_NONE;
  uint32_t start = 0;
};
