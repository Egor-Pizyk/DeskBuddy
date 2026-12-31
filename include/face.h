// Лицо: глаза, рот и эмоции.
#pragma once
#include "display.h"

enum Expression { CALM, HAPPY, SURPRISED, SCARED, DIZZY, TIRED };

// Обычное настроение, держится сколько угодно: CALM, TIRED или HAPPY.
void faceSetMood(Expression mood, uint32_t now);
// Временная эмоция: когда выйдет её время, вернётся обычное настроение.
void faceSet(Expression expression, uint32_t now);
void faceDraw(Canvas &canvas, uint32_t now);
