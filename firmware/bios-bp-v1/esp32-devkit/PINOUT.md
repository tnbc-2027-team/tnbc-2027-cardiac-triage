# BIOS monitor pinout: ESP32 Dev Module

| BIOS monitor | ESP32 pin | Notes |
|---|---|---|
| Tx pad | **GPIO27** | Through a **1 kΩ resistor** |
| Ground | GND | There's no ground pad beside Tx. Use the adaptor jack's negative where it meets the board. |
| Rx, Vcc, BT pads | not connected | Don't drive or short these |

`bios_uart_listener` can also listen to the Rx pad on GPIO26 (through 1 kΩ). It isn't needed for normal use.

## Before you connect

- **Measure first.** Tx to ground should be about 3.3 V with the BIOS on. Never connect anything above 3.3 V to an ESP32 pin.
- **Finding ground:** red probe on Tx, black probe on the point you think is ground. About +3.3 V means it's the right one. Do this with the ESP32 disconnected.
- **Join the grounds only.** Don't connect the ESP32's 3V3 or 5V pin to the BIOS board.
- **Don't power the BIOS from the ESP32.** The pump draws too much. Use its own batteries or adaptor.

## Safety

- Unplug the laptop's charger while the two boards are connected.
- Batteries are the better choice when the cuff is on someone. Keep the open board covered and don't touch it while it's on.
- **If ECG electrodes are on a person, use battery power only, for everything connected.**
