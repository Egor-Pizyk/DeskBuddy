// Claude Code traffic light. With no sessions it is just a lamp.
#pragma once
#include "claude_status.h"
#include "display.h"
#include "vec3.h"

void claudeDraw(Canvas &canvas, ClaudeState state, Vec3 up, uint32_t now);
