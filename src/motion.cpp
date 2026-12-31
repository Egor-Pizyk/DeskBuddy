#include "motion.h"

#include <Arduino.h>

#include "config.h"
#include "mpu.h"

static TaskHandle_t task;
static QueueHandle_t gestureQueue;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

// Shared data, access only under lock.
static MotionState state = {false, {0, 0, 0}, {0, 0, 0}, POSE_NONE, 0, 0};
static Calibration calibration;
static bool calibrated = false;

static volatile bool stopRequested = false;
static volatile bool stopped = false;

static void IRAM_ATTR onMpuInt() {
  BaseType_t woken = pdFALSE;
  vTaskNotifyGiveFromISR(task, &woken);
  if (woken) portYIELD_FROM_ISR();
}

static void motionTask(void *) {
  PoseFilter poseFilter;
  GestureDetector gestures;
  int errors = 0;
  uint32_t lastCheck = 0;

  for (;;) {
    // Wait for INT. If there is none, still read the sensor on timeout.
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20));
    if (stopRequested) {
      stopped = true;
      vTaskSuspend(nullptr);
    }
    uint32_t now = millis();
    if (now - lastCheck >= MPU_CHECK_MS) {
      lastCheck = now;
      if (!mpuConfigured() && mpuSetup()) {
        Serial.println("The sensor lost its settings and was set up again");
        portENTER_CRITICAL(&lock);
        state.repairs++;
        portEXIT_CRITICAL(&lock);
        continue;
      }
    }
    Vec3 sensor;
    bool ok = mpuRead(sensor);

    if (!ok) {
      portENTER_CRITICAL(&lock);
      state.sensorOk = false;
      portEXIT_CRITICAL(&lock);
      // The pauses are required: this task has high priority, without them loop() would stall.
      delay(20);
      if (++errors >= MPU_MAX_ERRORS) {
        delay(MPU_RETRY_MS);
        mpuBeginBus();
        Serial.printf("The sensor did not respond, restart: %s\n", mpuSetup() ? "ok" : "error");
        errors = 0;
      }
      continue;
    }
    errors = 0;

    Gesture gesture = gestures.update(sensor, now);
    if (gesture != GESTURE_NONE) {
      GestureEvent event = {gesture, gestures.peak};
      xQueueSend(gestureQueue, &event, 0);
    }

    portENTER_CRITICAL(&lock);
    bool haveCalibration = calibrated;
    Calibration c = calibration;
    portEXIT_CRITICAL(&lock);

    Vec3 screen = {0, 0, 0};
    if (haveCalibration) {
      screen = toScreenAxes(c, sensor);
      poseFilter.update(classifyPose(screen), now);
    }

    portENTER_CRITICAL(&lock);
    state.sensorOk = true;
    state.sensor = sensor;
    state.screen = screen;
    state.pose = poseFilter.stable;
    if (gestures.deviation > state.peak) state.peak = gestures.deviation;
    portEXIT_CRITICAL(&lock);
  }
}

bool motionBegin() {
  mpuBeginBus();
  bool ok = mpuSetup();
  gestureQueue = xQueueCreate(8, sizeof(GestureEvent));
  xTaskCreate(motionTask, "motion", 4096, nullptr, 3, &task);  // priority above loop()
  pinMode(PIN_MPU_INT, INPUT_PULLDOWN);
  attachInterrupt(digitalPinToInterrupt(PIN_MPU_INT), onMpuInt, RISING);
  return ok;
}

void motionStop() {
  stopRequested = true;
  for (int i = 0; i < 100 && !stopped; i++) delay(1);
}

void motionSetCalibration(const Calibration &c) {
  portENTER_CRITICAL(&lock);
  calibration = c;
  calibrated = true;
  portEXIT_CRITICAL(&lock);
}

MotionState motionState() {
  portENTER_CRITICAL(&lock);
  MotionState copy = state;
  state.peak = 0;
  portEXIT_CRITICAL(&lock);
  return copy;
}

bool motionNextGesture(GestureEvent &event) { return xQueueReceive(gestureQueue, &event, 0) == pdTRUE; }
