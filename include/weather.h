#pragma once
#include <stdint.h>

struct Weather {
  bool valid;
  float temperature, low, high;  // °C
  int code;                      // код WMO из Open-Meteo
  int sunrise, sunset;           // минуты от полуночи
};

enum WeatherKind { SKY_CLEAR, SKY_PARTLY, SKY_CLOUDY, SKY_FOG, SKY_RAIN, SKY_SNOW, SKY_STORM };

// Чистая функция, тест в test/test_weather.
WeatherKind weatherKind(int wmoCode);
