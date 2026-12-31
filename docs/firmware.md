# Firmware

PlatformIO, Arduino framework, C++. Library versions are pinned in `platformio.ini`.

## Setup

Copy `include/secrets.example.h` to `include/secrets.h` and fill it in. This file is not tracked by git.

| Setting | What it is | If empty |
|---|---|---|
| `WIFI_SSID`, `WIFI_PASSWORD` | 2.4 GHz network | the robot works offline |
| `OTA_PASSWORD` | password for over-the-air updates | OTA is off |
| `STATUS_SECRET` | key for statuses and diagnostics, generate with `openssl rand -hex 16` | statuses are not accepted |

Pins, thresholds, the time zone (`TIME_ZONE`) and the weather coordinates (`WEATHER_LATITUDE`, `WEATHER_LONGITUDE`) are in `include/config.h`. They are currently set to Kyiv.

## Commands

| Command | What it does |
|---|---|
| `pio run -t upload` | flash over USB |
| `pio run -e ota -t upload` | flash over Wi-Fi |
| `pio run -e hwtest -t upload` | hardware test: display, backlight, buttons, sensor, battery |
| `pio test -e native` | logic tests on the computer |
| `pio device monitor` | Serial output |

For OTA the computer and the robot must be on the same network. The robot answers at `deskbuddy.local` and must be awake. It does not fall asleep during the first 15 seconds after power-up.

You can leave the battery connected while flashing over USB if the power circuit is built [as in the diagram, with diodes](hardware.md#power). Do not plug in two USB cables at once.

## Calibration

Needed on first start, after assembling the case, and whenever the sides are detected incorrectly.

1. Hold both buttons for 3 seconds until the `Hold to calibrate` bar fills up.
2. Stand the cube so that the arrow on the screen points up and press any button. Do not touch it for 2 seconds.
3. Lay it with the screen facing the ceiling and press a button again.
4. Wait for `Calibrated`.

If no button is pressed for a minute, calibration is cancelled and the previous one is kept.

## Claude Code

Side 4 shows the state of your Claude Code sessions: working, waiting for a reply, done, error.

1. Set `STATUS_SECRET` and flash the robot.
2. In `scripts/claude_hooks.json` replace `/path/to/DeskBuddy/` with the path to your copy of the project.
3. Copy the contents to `~/.claude/settings.json`. If you already have hooks there, add the new ones to them instead of replacing them.

Only the state and the first 8 characters of the session ID are sent out. If the robot is off, the hook does not slow Claude Code down.

To send a status by hand:

```sh
curl -H "X-DeskBuddy-Key: $KEY" -H 'Content-Type: application/json' \
  -d '{"session":"test","state":"working"}' http://deskbuddy.local/api/status
```

States: `working`, `waiting`, `done`, `error`, `idle`.

## Power and sleep

| When | What the robot does |
|---|---|
| Nobody touches it for a minute | dims the screen |
| Face down for 3 seconds | deep sleep |
| Battery at 10 % or below | its face asks for a charge |
| Below 3.3 V | deep sleep, to protect the battery |

Motion and the buttons wake it up. It also checks once a minute whether it is time to wake up. The battery percentage is derived from voltage and is always approximate. This circuit cannot detect that the battery is charging.

## Diagnostics

Over Wi-Fi, without USB:

```sh
scripts/robot_state.sh
```

The script prints the sensor axes, pose, buttons, battery voltage, uptime and the reason for the last reset.

Over USB these keys work in Serial:

| Key | Action |
|---|---|
| `a`, `b`, `d` | button A, button B, both at once |
| `c` | calibration |
| `f` | leave 10 seconds on the timer |
| `1`, `2` | fake battery: almost empty, full |
| `0` | return to the real measurement |
