// Отличает нажатие одной кнопки от короткого и долгого нажатия обеих. Тесты в test/test_battery.
#pragma once
#include <stdint.h>

#include "config.h"

enum Press { PRESS_NONE, PRESS_A, PRESS_B, PRESS_BOTH, PRESS_BOTH_LONG };

struct ButtonPair {
  // aDown и bDown уже без дребезга. Возвращает каждое нажатие один раз.
  Press update(bool aDown, bool bDown, uint32_t now) {
    if (!aDown && !bDown) {
      Press result = PRESS_NONE;
      if (both && now - start < BOTH_SHORT_MS) result = PRESS_BOTH;
      if (waiting) result = single;  // отпустили раньше, чем истекло ожидание второй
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
    if (both && !(aDown && bDown) && now - start >= BOTH_SHORT_MS) both = false;  // не додержали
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

  // Доля пути до долгого нажатия, 0..1. Ноль, пока нажатие может оказаться коротким.
  float longProgress(uint32_t now) const {
    uint32_t held = now - start;
    return both && held >= BOTH_SHORT_MS ? (float)held / BOTH_LONG_MS : 0;
  }

 private:
  bool held = false;     // хотя бы одна кнопка нажата
  bool waiting = false;  // ждём, не нажмут ли вторую
  bool both = false;
  Press single = PRESS_NONE;
  uint32_t start = 0;
};
