# Case and assembly

![All parts in assembly order](images/exploded.png)

## Printing

The models are in the [`models/`](../models) folder in STEP format. PrusaSlicer, OrcaSlicer and Bambu Studio can open it.

PLA or PETG, 0.4 nozzle, 0.2 layer height, 3 perimeters, 20 % infill. No supports are needed if the parts are placed as described in the table.

**The parts are saved in the position they take in the assembled case.** The lid, the clamp and the pads must be rotated before printing.

| File | Qty | Colour | What it is | How to place it on the bed |
|---|---|---|---|---|
| `01_body` | 1 | blue | Body | as is, face down |
| `02_mask` | 1 | black | Display mask and battery compartment. A textured bed gives a matte mask | as is |
| `03_display_clamp` | 1 | any | Display clamp, shields the battery from screws and solder joints | **flip**, solid side down |
| `04_sled` | 1 | any | Sled for the TP4056, ESP32 and MPU-6050 | as is |
| `05_lid` | 1 | blue | Back lid: USB-C, buttons, ventilation | **flip**, outer side down |
| `06_button_holder` | 1 | any | Holder for two 6×6×7 buttons | as is, pockets up |
| `07_button_cap_1`, `07_button_cap_2` | 1 each | white | Button caps, identical | as is, wide side down |
| `08_pad_1` … `08_pad_4` | 1 each | white | Side pads with 1–4 dots, glued on | **lay flat**, larger side down |

Size of the assembled case without the pads: 54 × 54 × 46 mm.

Before printing the whole set, compare the cut-outs for the display, TP4056, ESP32 and buttons with your own modules: board sizes vary between sellers.

## Before the case

1. Replace R3 on the TP4056 (marked 122) with 3.9 kΩ.
2. Solder the power circuit on the bench and [check it with a multimeter](hardware.md#check-with-a-multimeter).
3. Flash `hwtest` and check the display, the sensor and both buttons.
4. Flash the main firmware with `OTA_PASSWORD` set and **make sure an update over Wi-Fi goes through**. The ESP32 port will be closed off later.

## Assembly

| Front view | Back view |
|---|---|
| ![Inside the case, front view](images/inside_front.png) | ![Inside the case, back view](images/inside_back.png) |

In the back view: the purple MPU-6050, the orange button holder, the black ESP32-C3 on its shelf and the blue TP4056 below it.

1. If the display has a pin header, desolder it. Solder the wires straight to the board and lay them along it.
2. Put the display into the mask. Turn it on and slide it up or down until the picture is centred in the window. Fasten the clamp with M2 × 4 screws.
3. Stick foam tape to the clamp and put the battery into its compartment. Lead the wires out through the cut-out at the top or bottom.
4. Slide the TP4056 into its rails with the connector facing back. Attach the ESP32 to the shelf with double-sided tape and screw down the MPU-6050 with M2 × 4 screws.
5. Insert the mask into the body from the back, then the sled. The corner posts prevent misalignment.
6. Put the caps into the lid and the buttons into the holder, then fasten the holder with M2 × 8 screws.
7. Close the lid with four M2 × 8 screws.
8. Glue on the pads: 1 on top, the rest counterclockwise as seen from the face.
9. Run the [calibration](firmware.md#calibration): the sensor may sit differently after assembly.
