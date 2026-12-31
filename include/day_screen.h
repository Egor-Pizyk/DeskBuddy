// Screens of the Day mode: clock and weather.
#pragma once
#include <time.h>

#include "display.h"
#include "weather.h"

struct DayData {
  bool online;
  bool timeValid;
  tm time;
  Weather weather;
};

constexpr int DAY_PAGES = 2;

void dayDraw(Canvas &canvas, int page, const DayData &data);
