// Wi-Fi, OTA, время, погода и приём статуса Claude Code. Без сети остальные режимы работают как обычно.
#pragma once
#include "claude_status.h"
#include "weather.h"

// onOta вызывается во время прошивки по воздуху, percent от 0 до 100.
void netBegin(void (*onOta)(int percent));
void netLoop();  // вызывать в каждом loop()

bool netConnected();
bool timeIsValid();
Weather netWeather();
ClaudeState netClaudeState();
