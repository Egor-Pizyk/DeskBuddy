// Reads the sensor in a separate task so drawing and networking do not disturb gestures.
#pragma once
#include "gestures.h"
#include "orientation.h"

struct MotionState {
  bool sensorOk;
  Vec3 sensor;  // last sample in sensor axes
  Vec3 screen;  // the same in screen axes, zeros without calibration
  Pose pose;    // stable pose
  float peak;   // strongest jolt since the previous motionState() call
  int repairs;  // how many times the sensor lost its settings and was set up again
};

struct GestureEvent {
  Gesture gesture;
  float peak;  // g
};

bool motionBegin();
void motionStop();  // before a restart, so a transfer with the sensor is not cut off
void motionSetCalibration(const Calibration &calibration);
MotionState motionState();
bool motionNextGesture(GestureEvent &event);
