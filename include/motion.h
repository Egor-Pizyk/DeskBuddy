// Опрос датчика в отдельной задаче, чтобы рисование и сеть не мешали жестам.
#pragma once
#include "gestures.h"
#include "orientation.h"

struct MotionState {
  bool sensorOk;
  Vec3 sensor;  // последнее измерение в осях датчика
  Vec3 screen;  // оно же в осях экрана, нули без калибровки
  Pose pose;    // устойчивое положение
  float peak;   // самый сильный толчок с прошлого вызова motionState()
  int repairs;  // сколько раз датчик терял настройки и был настроен заново
};

struct GestureEvent {
  Gesture gesture;
  float peak;  // g
};

bool motionBegin();
void motionStop();  // перед перезагрузкой, чтобы не оборвать обмен с датчиком
void motionSetCalibration(const Calibration &calibration);
MotionState motionState();
bool motionNextGesture(GestureEvent &event);
