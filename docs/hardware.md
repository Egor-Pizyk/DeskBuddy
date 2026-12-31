# Hardware

## Parts

### Electronics

| Part | Qty | Purpose |
|---|---|---|
| ESP32-C3 SuperMini, 4 MB flash | 1 | controller |
| ST7789 240×240 display, SPI, 7 pins, no CS | 1 | picture |
| MPU-6050 module | 1 | orientation, knocks, shaking |
| TP4056 module with USB-C, protection and OUT+ / OUT− pads | 1 | battery charging |
| Li-Po 3.7 V 700 mAh with a protection board | 1 | power |
| Tactile button 6×6×7 mm | 2 | buttons A and B |
| Schottky diode 1N5819 | 2 | D1 and D2, choose between USB and battery |
| Resistor 100 kΩ | 2 | R1 and R2, divider for battery measurement |
| Resistor 3.9 kΩ, SMD 0603 | 1 | replaces R3 on the TP4056 |
| Capacitor 100 µF, 10 V or higher | 1 | C1, covers voltage dips caused by Wi-Fi |

### Fasteners and mounting

| Part | Qty | Purpose |
|---|---|---|
| M2 × 8 self-tapping screw | 6 | lid (4) and button holder (2) |
| M2 × 4 self-tapping screw | 6 | display and MPU-6050 |
| 30 AWG wire | | wiring |
| Foam tape 0.5–1 mm | | battery |
| Double-sided tape | | ESP32 on its shelf |
| Glue | | dotted pads |

### Tools

Soldering iron, multimeter, 3D printer, USB-C data cable.

## Diagram

![Wiring diagram](images/wiring.png)

## Connections

| ESP32-C3 | Connects to | Purpose |
|---|---|---|
| 5V | cathodes of D1 and D2, C1 plus | power |
| GND | OUT−, display and MPU GND, buttons, R2, C1 minus | common ground |
| 3V3 | display VCC, MPU-6050 VCC | power for the modules |
| GPIO6 | display SCK | SPI clock |
| GPIO5 | display SDA | SPI data |
| GPIO7 | display RES | reset |
| GPIO9 | display DC | command or data |
| GPIO10 | display BLK | brightness, PWM |
| GPIO20 | MPU-6050 SDA | I²C data |
| GPIO21 | MPU-6050 SCL | I²C clock |
| GPIO0 | MPU-6050 INT | wake on motion |
| GPIO1 | midpoint of R1 and R2 | battery level |
| GPIO4 | button A to GND | previous screen, timer pause |
| GPIO3 | button B to GND | next screen, timer reset |
| GPIO2, GPIO8 | leave unconnected | affect boot |

An early version of the diagram had the display's SCK and SDA swapped. The correct wiring is the one shown here: **SCK to GPIO6, SDA to GPIO5**. If you have already soldered them the other way round, swap `PIN_LCD_SCK` and `PIN_LCD_MOSI` in `include/config.h`.

Leave AD0, XDA and XCL on the MPU-6050 unconnected.

## Power

- USB powers the board through D1, the battery through D2. The diodes keep 5 V from flowing back into the battery. The stripe on each diode faces the 5V pin.
- R1 connects to OUT+, **before** diode D2. Otherwise the battery level reads too low.
- R3 on the TP4056 (marked 122) sets the charging current to 1 A, which is too much for 700 mAh. With a 3.9 kΩ resistor the current is about 0.3 A.

> **Do not connect the battery to the 3V3 pin.** A charged Li-Po reaches 4.2 V, while the ESP32-C3 is rated for 3.6 V at most. Only the 5V pin goes through the voltage regulator.

## Check with a multimeter

1. **Ground.** IN− and OUT− on the TP4056 must have continuity. If they do not, join them with a wire. B− stays separate, do not connect it to the common ground.
2. **Power.** The 5V pin reads about 4.7 V with the cable plugged in. Without the cable it reads 0.3 V less than the battery.
3. **Backlight.** Measure the current from 3.3 V to BLK. If it is above 20 mA, use a transistor instead of connecting BLK directly to GPIO10.

## If the display does not work

| Symptom | What to check |
|---|---|
| Backlight is on but there is no picture | whether SCK and SDA are swapped. A display without CS needs SPI mode 3, which the firmware already uses |
| Red and blue are swapped | `LCD_RGB_ORDER` in `include/config.h` |
| Colours look like a negative | `LCD_INVERT` |
| Noise | lower `LCD_SPI_HZ` to 20000000 |
