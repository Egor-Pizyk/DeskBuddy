// Cube orientation. Pure logic without hardware, tests in test/test_motion.
//
// Screen axes as seen by the viewer: x right, y up, z towards the viewer.
// At rest the accelerometer reports a 1 g vector pointing up.
#pragma once
#include <stdint.h>

#include "vec3.h"

// Directions "top of the screen" and "from the screen to the viewer" in sensor axes.
struct Calibration {
  Vec3 up;
  Vec3 out;
};

// FACE_1..FACE_4: the cube stands on a face, the number matches the mode number.
enum Pose { POSE_NONE, FACE_1, FACE_2, FACE_3, FACE_4, SCREEN_UP, SCREEN_DOWN };

// upSample: measured with the top of the screen facing up. outSample: with the screen facing the ceiling.
// false if the samples do not look like gravity or are not perpendicular.
bool makeCalibration(Vec3 upSample, Vec3 outSample, Calibration &result);

Vec3 toScreenAxes(const Calibration &calibration, Vec3 sensor);
Pose classifyPose(Vec3 screen);

inline bool isFace(Pose pose) { return pose >= FACE_1 && pose <= FACE_4; }

// Rotation for setRotation() that keeps the picture upright on this face.
int rotationForFace(Pose face);

// Converts a vector from screen axes to the axes of the image rotated for this face.
Vec3 toImageAxes(Pose face, Vec3 screen);

// Changes the pose only after the new one has lasted POSE_HOLD_MS.
struct PoseFilter {
  Pose stable = POSE_NONE;
  Pose candidate = POSE_NONE;
  uint32_t since = 0;

  bool update(Pose seen, uint32_t now);  // true if stable has changed
};
