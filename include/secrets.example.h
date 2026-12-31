// Copy to include/secrets.h and fill in. secrets.h itself is not tracked by git.
#pragma once

// 2.4 GHz network. Empty name: the robot works without Wi-Fi.
#define WIFI_SSID ""
#define WIFI_PASSWORD ""

// Password for over-the-air updates. Empty: OTA is off.
#define OTA_PASSWORD ""

// Secret for POST /api/status, sent by the Claude Code hooks. Empty: the endpoint is off.
// Generate with: openssl rand -hex 16
#define STATUS_SECRET ""
