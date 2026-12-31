// Калибровка осей датчика и её хранение в NVS.
#pragma once
#include "button.h"
#include "display.h"
#include "orientation.h"

bool loadCalibration(Calibration &calibration);

// Ведёт по двум шагам на экране и в Serial. Шаг подтверждает любая кнопка или Enter.
// Блокирует loop(), но OTA при этом работает. Результат сохраняет в NVS.
// false: никто не нажал кнопку за CALIB_TIMEOUT_MS, старая калибровка не изменилась.
bool runCalibration(Display &lcd, Button &a, Button &b, Calibration &result);
