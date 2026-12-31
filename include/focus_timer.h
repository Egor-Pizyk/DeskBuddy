// Focus timer. Pure logic without hardware, tests in test/test_focus.
#pragma once
#include <stdint.h>

#include "config.h"

struct FocusTimer {
  uint32_t leftMs = FOCUS_MS;
  bool running = false;
  bool finished = false;
  uint32_t finishedAt = 0;

  // Placed on the face: start. Taken off: pause. May be called every frame.
  void setOnFace(bool on, uint32_t now);
  void toggle(uint32_t now);  // pause and resume, or a new countdown after the end
  void reset();               // full time, paused
  bool update(uint32_t now);  // true once when time is up

 private:
  bool onFace = false;
  uint32_t lastMs = 0;

  void start(uint32_t now);
};
