# DeskBuddy

<img src="docs/images/case.png" alt="Cube robot with a face on its screen" width="560">

A desktop cube robot built on the ESP32-C3 with a 240×240 display. The side it stands on sets the mode: turn the cube and the face gives way to a timer, the weather or a traffic light for Claude Code.

## Modes

The number of dots on the top side shows the mode. Turn the cube to the right and the number goes up.

| Side | What it shows | Button A | Button B |
|---|---|---|---|
| 1. Face | Blinks and looks around. A knock surprises it, shaking makes it dizzy, lifting scares it | joy | no action |
| 2. Focus | 25-minute timer. Runs while the cube stands on this side | pause and resume | reset |
| 3. Day | Time and weather | previous screen | next screen |
| 4. Light | Claude Code traffic light with a lamp, and a "window to the street" | previous screen | next screen |

| Action | Result |
|---|---|
| Short press of both buttons on side 1 | battery level |
| Hold both buttons for 3 seconds | sensor calibration |
| Lay face down for 3 seconds | sleep, woken by motion or buttons |

At 10 % and below the robot's face asks for a charge, and it is happy when fully charged. The face and the timer work fully without Wi-Fi.

## Wiring

![Wiring diagram](docs/images/wiring.png)

Connection table, parts list and checks before power-up: [docs/hardware.md](docs/hardware.md).

## Quick start

You need [PlatformIO](https://platformio.org/install/cli).

```sh
git clone https://github.com/Egor-Pizyk/DeskBuddy.git
cd DeskBuddy
cp include/secrets.example.h include/secrets.h   # add your Wi-Fi and OTA password
pio run -e hwtest -t upload                      # hardware test
pio run -t upload                                # main firmware
```

On first start the robot asks for calibration: follow the instructions on the screen.

**Set `OTA_PASSWORD` before closing the case.** The ESP32 port ends up under the lid, so after that you can only update over Wi-Fi.

## Documentation

- [Hardware](docs/hardware.md): parts, pinout, power, multimeter checks
- [Case and assembly](docs/assembly.md): printing and assembly order
- [Firmware](docs/firmware.md): setup, OTA, calibration, Claude Code, diagnostics

## Project structure

| Folder | Contents |
|---|---|
| `include/config.h` | all pins and thresholds |
| `src/` | firmware, with `hwtest.cpp` for the hardware test |
| `test/` | logic tests that run on the computer |
| `scripts/` | OTA, Claude Code hooks, diagnostics |
| `models/` | case parts for 3D printing, STEP |
| `docs/` | documentation |

## License

[MIT](LICENSE)
