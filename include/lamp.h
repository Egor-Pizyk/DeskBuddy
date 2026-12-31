// Lamp with a liquid that flows when the cube is tilted.
#pragma once
#include "display.h"
#include "vec3.h"

struct LampStyle {
  uint8_t r, g, b;
  float background;  // background brightness, 0..1
  float speed;       // 1: normal speed
  float highlight;   // how white the middle of a blob gets, 0..1
};

// up: the upward direction in image axes, see toImageAxes().
void lampDraw(Canvas &canvas, const LampStyle &style, Vec3 up);
