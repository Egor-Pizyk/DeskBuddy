#include "weather.h"

// Codes: https://open-meteo.com/en/docs, section WMO Weather interpretation codes.
WeatherKind weatherKind(int code) {
  if (code <= 1) return SKY_CLEAR;
  if (code == 2) return SKY_PARTLY;
  if (code == 3) return SKY_CLOUDY;
  if (code == 45 || code == 48) return SKY_FOG;
  if (code >= 95) return SKY_STORM;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return SKY_SNOW;
  if (code >= 51) return SKY_RAIN;
  return SKY_CLOUDY;
}
