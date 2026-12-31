// Sensor axis calibration and its storage in NVS.
#pragma once
#include "button.h"
#include "display.h"
#include "orientation.h"

bool loadCalibration(Calibration &calibration);

// Guides through two steps on the screen and in Serial. Any button or Enter confirms a step.
// Blocks loop(), but OTA keeps working. Saves the result to NVS.
// false: no button was pressed within CALIB_TIMEOUT_MS, the old calibration is unchanged.
bool runCalibration(Display &lcd, Button &a, Button &b, Calibration &result);
