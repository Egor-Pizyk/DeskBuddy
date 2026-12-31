#include "orientation.h"

#include "config.h"

static bool looksLikeGravity(Vec3 v) {
  float g = length(v);
  return g >= POSE_GRAVITY_MIN && g <= POSE_GRAVITY_MAX;
}

bool makeCalibration(Vec3 upSample, Vec3 outSample, Calibration &result) {
  if (!looksLikeGravity(upSample) || !looksLikeGravity(outSample)) return false;
  Vec3 out = outSample * (1 / length(outSample));
  Vec3 up = upSample * (1 / length(upSample));
  float overlap = dot(up, out);
  if (fabsf(overlap) > CALIB_MAX_DOT) return false;
  up = up - out * overlap;  // убираем небольшой наклон куба при замере
  result.up = up * (1 / length(up));
  result.out = out;
  return true;
}

Vec3 toScreenAxes(const Calibration &calibration, Vec3 sensor) {
  Vec3 right = cross(calibration.up, calibration.out);
  return {dot(sensor, right), dot(sensor, calibration.up), dot(sensor, calibration.out)};
}

Pose classifyPose(Vec3 s) {
  if (!looksLikeGravity(s)) return POSE_NONE;
  if (s.z > POSE_AXIS_G) return SCREEN_UP;
  if (s.z < -POSE_AXIS_G) return SCREEN_DOWN;
  // Куб повернули вправо на 90°: вверх теперь смотрит бывшая левая сторона экрана.
  if (s.y > POSE_AXIS_G) return FACE_1;
  if (s.x < -POSE_AXIS_G) return FACE_2;
  if (s.y < -POSE_AXIS_G) return FACE_3;
  if (s.x > POSE_AXIS_G) return FACE_4;
  return POSE_NONE;
}

int rotationForFace(Pose face) {
  // setRotation() крутит картинку вправо, а нам нужно компенсировать поворот куба влево.
  return (4 - (face - FACE_1)) % 4;
}

Vec3 toImageAxes(Pose face, Vec3 s) {
  if (face == FACE_2) return {s.y, -s.x, s.z};
  if (face == FACE_3) return {-s.x, -s.y, s.z};
  if (face == FACE_4) return {-s.y, s.x, s.z};
  return s;
}

bool PoseFilter::update(Pose seen, uint32_t now) {
  if (seen != candidate) {
    candidate = seen;
    since = now;
  }
  if (candidate == POSE_NONE || candidate == stable) return false;
  if (now - since < POSE_HOLD_MS) return false;
  stable = candidate;
  return true;
}
