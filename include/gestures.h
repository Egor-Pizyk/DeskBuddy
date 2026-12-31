// Жесты по акселерометру. Чистая логика без железа, тесты в test/test_motion.
#pragma once
#include <stdint.h>

#include "vec3.h"

enum Gesture { GESTURE_NONE, KNOCK, LIFT, SHAKE };

struct GestureDetector {
  float deviation = 0;  // ускорение без силы тяжести в последнем измерении
  float peak = 0;       // максимум deviation за текущее движение

  // Вызывать на каждое измерение, оси любые.
  Gesture update(Vec3 accel, uint32_t now);

 private:
  bool started = false;
  uint32_t lastMs = 0;
  Vec3 gravity = {0, 0, 0};
  float activity = 0;

  bool moving = false;
  bool fromRest = false;  // движение началось из покоя
  bool lifted = false;
  uint32_t moveStart = 0;
  uint32_t lastActiveMs = 0;

  int swings = 0;
  Vec3 swingDirection = {0, 0, 0};
  uint32_t swingMs = 0;
  bool shakePaused = false;
  uint32_t shakeMs = 0;

  bool detectShake(Vec3 motion, uint32_t now);
};
