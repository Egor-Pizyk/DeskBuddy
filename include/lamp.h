// Лампа с жидкостью, которая течёт при наклоне куба.
#pragma once
#include "display.h"
#include "vec3.h"

struct LampStyle {
  uint8_t r, g, b;
  float background;  // яркость фона, 0..1
  float speed;       // 1: обычная скорость
  float highlight;   // насколько белеет середина капли, 0..1
};

// up: направление вверх в осях картинки, см. toImageAxes().
void lampDraw(Canvas &canvas, const LampStyle &style, Vec3 up);
