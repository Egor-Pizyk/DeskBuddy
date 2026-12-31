// Таймер фокуса. Чистая логика без железа, тесты в test/test_focus.
#pragma once
#include <stdint.h>

#include "config.h"

struct FocusTimer {
  uint32_t leftMs = FOCUS_MS;
  bool running = false;
  bool finished = false;
  uint32_t finishedAt = 0;

  // Поставили на грань: старт. Убрали: пауза. Вызывать можно каждый кадр.
  void setOnFace(bool on, uint32_t now);
  void toggle(uint32_t now);  // пауза и продолжение, после окончания новый отсчёт
  void reset();               // полное время, стоит на паузе
  bool update(uint32_t now);  // true один раз, когда время вышло

 private:
  bool onFace = false;
  uint32_t lastMs = 0;

  void start(uint32_t now);
};
