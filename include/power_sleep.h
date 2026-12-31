// Deep sleep. Woken by motion, buttons, and a self-check timer every SLEEP_CHECK_S.
#pragma once
#include "display.h"

// Call first in setup(). If the timer woke the robot and the reason for sleep remains,
// it goes back to sleep at once without turning the screen on.
void sleepCheckOnBoot();
void sleepNow(Display &lcd, bool lowBattery);
bool wokeFromSleep();
