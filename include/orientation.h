// Ориентация куба. Чистая логика без железа, тесты в test/test_motion.
//
// Оси экрана, если смотреть на него: x вправо, y вверх, z на зрителя.
// Акселерометр в покое показывает вектор длиной 1 g, направленный вверх.
#pragma once
#include <stdint.h>

#include "vec3.h"

// Направления «верх экрана» и «от экрана к зрителю» в осях датчика.
struct Calibration {
  Vec3 up;
  Vec3 out;
};

// FACE_1..FACE_4: куб стоит на грани, номер совпадает с номером режима.
enum Pose { POSE_NONE, FACE_1, FACE_2, FACE_3, FACE_4, SCREEN_UP, SCREEN_DOWN };

// upSample: замер, когда верх экрана смотрит вверх. outSample: экран смотрит в потолок.
// false, если замеры не похожи на силу тяжести или не перпендикулярны.
bool makeCalibration(Vec3 upSample, Vec3 outSample, Calibration &result);

Vec3 toScreenAxes(const Calibration &calibration, Vec3 sensor);
Pose classifyPose(Vec3 screen);

inline bool isFace(Pose pose) { return pose >= FACE_1 && pose <= FACE_4; }

// Поворот для setRotation(), при котором картинка на этой грани стоит ровно.
int rotationForFace(Pose face);

// Переводит вектор из осей экрана в оси картинки, повёрнутой для этой грани.
Vec3 toImageAxes(Pose face, Vec3 screen);

// Меняет положение, только если новое продержалось POSE_HOLD_MS.
struct PoseFilter {
  Pose stable = POSE_NONE;
  Pose candidate = POSE_NONE;
  uint32_t since = 0;

  bool update(Pose seen, uint32_t now);  // true, если stable изменилось
};
