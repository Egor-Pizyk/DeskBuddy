// Minimal MPU-6050 driver: accelerometer and INT pin only.
#pragma once
#include <stdint.h>

#include "vec3.h"

void mpuBeginBus();
int mpuWhoAmI();   // register value, or -1 if the sensor does not respond
bool mpuSetup();   // ±4 g, 200 samples per second, an INT pulse for each
bool mpuConfigured();  // false if the sensor was reset, for example by a power glitch
void mpuWatchForMotion();  // sleep mode: INT goes high on motion
bool mpuRead(Vec3 &out);  // in g, in sensor axes
