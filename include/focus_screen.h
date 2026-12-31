// Экран таймера фокуса.
#pragma once
#include "display.h"
#include "focus_timer.h"

void focusDraw(Canvas &canvas, const FocusTimer &timer, uint32_t now);
