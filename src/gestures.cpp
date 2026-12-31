#include "gestures.h"

#include "config.h"

// Shake: several strong swings in a row, each opposite to the previous one.
bool GestureDetector::detectShake(Vec3 motion, uint32_t now) {
  if (shakePaused && now - shakeMs < SHAKE_PAUSE_MS) return false;
  shakePaused = false;
  if (deviation < SHAKE_G) return false;

  uint32_t gap = now - swingMs;
  if (swings == 0 || gap > SHAKE_SWING_MAX_MS) {
    swings = 1;
  } else if (gap >= SHAKE_SWING_MIN_MS && dot(motion, swingDirection) < 0) {
    swings++;
  } else {
    return false;
  }
  swingDirection = motion;
  swingMs = now;
  if (swings < SHAKE_SWINGS) return false;

  swings = 0;
  shakePaused = true;
  shakeMs = now;
  return true;
}

Gesture GestureDetector::update(Vec3 accel, uint32_t now) {
  if (!started) {
    started = true;
    gravity = accel;
    lastMs = now;
    lastActiveMs = now;
    return GESTURE_NONE;
  }
  float dt = now - lastMs;
  lastMs = now;

  Vec3 motion = accel - gravity;
  gravity = gravity + motion * (dt / (GRAVITY_TAU_MS + dt));
  deviation = length(motion);
  activity *= ACTIVITY_TAU_MS / (ACTIVITY_TAU_MS + dt);
  if (deviation > activity) activity = deviation;

  if (detectShake(motion, now)) {
    lifted = true;  // do not also count a shake as a lift
    return SHAKE;
  }

  if (activity > MOVE_G) {
    if (!moving) {
      moving = true;
      fromRest = now - lastActiveMs >= REST_MS;
      lifted = false;
      moveStart = now;
      peak = 0;
    }
    lastActiveMs = now;
    if (deviation > peak) peak = deviation;
    if (fromRest && !lifted && now - moveStart >= LIFT_MS) {
      lifted = true;
      return LIFT;
    }
    return GESTURE_NONE;
  }

  // In a smooth movement acceleration briefly passes through zero, so wait for quiet.
  if (moving && now - lastActiveMs >= MOVE_END_MS) {
    moving = false;
    if (fromRest && !lifted && peak >= KNOCK_G) return KNOCK;
  }
  return GESTURE_NONE;
}
