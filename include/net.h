// Wi-Fi, OTA, time, weather and Claude Code status. Without a network the other modes work as usual.
#pragma once
#include "claude_status.h"
#include "weather.h"

// onOta is called during an over-the-air update, percent is 0 to 100.
void netBegin(void (*onOta)(int percent));
void netLoop();  // call in every loop()

bool netConnected();
bool timeIsValid();
Weather netWeather();
ClaudeState netClaudeState();
