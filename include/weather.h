#pragma once
#include <stdint.h>

struct Weather {
  bool valid;
  float temperature, low, high;  // °C
  int code;                      // WMO code from Open-Meteo
  int sunrise, sunset;           // minutes since midnight
};

enum WeatherKind { SKY_CLEAR, SKY_PARTLY, SKY_CLOUDY, SKY_FOG, SKY_RAIN, SKY_SNOW, SKY_STORM };

// Pure function, test in test/test_weather.
WeatherKind weatherKind(int wmoCode);
