#include "focus_timer.h"

void FocusTimer::start(uint32_t now) {
  if (finished) reset();
  running = true;
  lastMs = now;
}

void FocusTimer::reset() {
  leftMs = FOCUS_MS;
  running = false;
  finished = false;
}

void FocusTimer::setOnFace(bool on, uint32_t now) {
  if (on == onFace) return;
  update(now);  // учесть время до этого момента
  onFace = on;
  if (on) {
    start(now);
  } else {
    running = false;
  }
}

void FocusTimer::toggle(uint32_t now) {
  if (!onFace) return;
  update(now);
  if (running) {
    running = false;
  } else {
    start(now);
  }
}

bool FocusTimer::update(uint32_t now) {
  if (!running) return false;
  uint32_t elapsed = now - lastMs;
  lastMs = now;
  if (elapsed < leftMs) {
    leftMs -= elapsed;
    return false;
  }
  leftMs = 0;
  running = false;
  finished = true;
  finishedAt = now;
  return true;
}
