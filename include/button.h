// Кнопка на GND с антидребезгом.
#pragma once
#include <Arduino.h>

#include "config.h"

struct Button {
  int pin;
  bool down = false;
  bool lastRaw = false;
  uint32_t changedAt = 0;

  explicit Button(int p) : pin(p) {}

  void begin() { pinMode(pin, INPUT_PULLUP); }

  // Возвращает true один раз на каждое нажатие.
  bool pressed() {
    bool raw = digitalRead(pin) == LOW;
    if (raw != lastRaw) {
      lastRaw = raw;
      changedAt = millis();
    }
    if (raw == down || millis() - changedAt < DEBOUNCE_MS) return false;
    down = raw;
    return down;
  }
};
