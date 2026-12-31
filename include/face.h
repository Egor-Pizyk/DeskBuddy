// Face: eyes, mouth and emotions.
#pragma once
#include "display.h"

enum Expression { CALM, HAPPY, SURPRISED, SCARED, DIZZY, TIRED };

// Base mood that lasts as long as needed: CALM, TIRED or HAPPY.
void faceSetMood(Expression mood, uint32_t now);
// Temporary emotion: the base mood returns when its time is up.
void faceSet(Expression expression, uint32_t now);
void faceDraw(Canvas &canvas, uint32_t now);
