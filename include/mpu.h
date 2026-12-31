// Минимальный драйвер MPU-6050: только акселерометр и вывод INT.
#pragma once
#include <stdint.h>

#include "vec3.h"

void mpuBeginBus();
int mpuWhoAmI();   // значение регистра или -1, если датчик не отвечает
bool mpuSetup();   // ±4 g, 200 измерений в секунду, импульс INT на каждое
bool mpuConfigured();  // false, если датчик сбросился, например при скачке питания
void mpuWatchForMotion();  // режим для сна: INT высокий при движении
bool mpuRead(Vec3 &out);  // в g, в осях датчика
