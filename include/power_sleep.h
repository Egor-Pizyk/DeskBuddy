// Глубокий сон. Будят движение, кнопки и раз в SLEEP_CHECK_S таймер для самопроверки.
#pragma once
#include "display.h"

// Вызывать первым в setup(). Если разбудил таймер, а причина сна не исчезла,
// сразу засыпает снова, не включая экран.
void sleepCheckOnBoot();
void sleepNow(Display &lcd, bool lowBattery);
bool wokeFromSleep();
