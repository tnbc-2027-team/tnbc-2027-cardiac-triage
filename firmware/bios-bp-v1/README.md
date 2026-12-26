# BIOS blood pressure monitor over UART (v1)

Reads live cuff pressure and the final SYS / DIA / pulse from an off-the-shelf BIOS upper-arm monitor, using an ESP32. We reverse-engineered the messages from four unused pads on its board (Rx, Tx, Vcc, BT), probably meant for a Bluetooth module.

- **Status:** tested on hardware on 2026-12-25. The decoded readings matched the monitor's own screen.
- **What it's for:** building the screen and triage flow with real BP readings, and a reference to compare our own BP circuit against. The BIOS does the BP calculation here, not our code, so this is a prototyping step and not our final BP subsystem.

## What's in here

| Path | What it is |
|---|---|
| `esp32-devkit/bios_bp_reader/` | Prints clean cuff pressure and the final result. **Start here.** |
| `esp32-devkit/bios_uart_listener/` | The tool used to find the speed and see the raw bytes. Useful for other devices too. |
| `esp32-devkit/PINOUT.md` | Wiring and safety |
| `PROTOCOL.md` | What every message means |

## How to run it

1. Wire it using `esp32-devkit/PINOUT.md`.
2. Open `bios_bp_reader.ino`, pick **ESP32 Dev Module** and the port, and upload. No extra libraries needed.
3. Open the Serial Monitor at **115200 baud** and take a reading on the BIOS.

Example output:

```
Cuff pressure: 70 mmHg
Cuff pressure: 68 mmHg
RESULT  120 / 80 mmHg   pulse 75
```

A line starting with `Unknown message` is something we haven't decoded yet, possibly an error code. Add it to `PROTOCOL.md`.

## Limits

- Live pressure arrives about 4 times per second in whole mmHg. That's too slow and coarse to build our own oscillometric algorithm on. For that we need our own pressure sensor (MPRLS) on the air line.
- It only listens. It can't start or stop a reading.

## Troubleshooting

| Problem | Fix |
|---|---|
| Nothing prints | With the BIOS on, check for about 3.3 V on GPIO27. If it's missing, the Tx or GND wire is loose. |
| Cuff only reaches about 5 mmHg | Not caused by the UART. Look for an air leak: hoses to the pump, valve and sensor, and the valve's wires. |
| Listener shows no data | Sending `m` hides the data for 90 s while it measures the speed. We already know it's 9600, so don't send anything. |

## Versions

| Version | Date | Who | What changed |
|---|---|---|---|
| v1 | 2026-12-25 | Arta | First working version: UART found, messages decoded, readings match the monitor's screen |
