# SpO₂ + blood pressure firmware v1

SpO₂ and heart rate from the MAX30102 clip, plus blood pressure from the BIOS monitor, on one ESP32.

- **Works with:** MAX30102 board (MAXREFDES117#) and the BIOS monitor wired as in `firmware/bios-bp-v1`
- **Status:** written 2026-12-25. **Not yet tested on hardware**, and not yet compiled in the Arduino IDE. The logic was checked in a simulated session (finger on, BP reading, failed reading, clip unplugged). Both halves come from code that already works separately: `ecg-spo2-v1` and `bios-bp-v1`.

ECG is left out on purpose until the new dry-electrode version is ready. Its pins are still free.

## Wiring

| Part | ESP32 pin |
|---|---|
| MAX30102 VIN | 3V3 (not 5V) |
| MAX30102 GND | GND |
| MAX30102 SDA | GPIO21 |
| MAX30102 SCL | GPIO22 |
| BIOS Tx, through 1 kΩ | GPIO27 |
| BIOS ground | GND |

Read the safety notes in `../bios-bp-v1/esp32-devkit/PINOUT.md` first.

## How to run it

1. Install **"SparkFun MAX3010x Pulse and Proximity Sensor Library"** (Library Manager).
2. Upload `spo2_bp_esp32.ino` as **ESP32 Dev Module** and open the Serial Monitor at **115200 baud**.
3. Put the clip on the hand **without** the cuff. The cuff stops the pulse in its own arm while it's inflated.
4. Wait 5–10 s for SpO₂, then start a BP reading on the BIOS.

One status line per second:

```
SpO2: 98%  HR: 75  |  BP: measuring, cuff 122 mmHg
SpO2: 98%  HR: 75  |  BP: 120/80  pulse 75  (5 s ago)
```

A new reading clears the old BP straight away. If no result comes, it shows `FAILED, try again`.

**This isn't the CSV format from `ecg-spo2-v1`, so Leo and the Live Plotter can't read it yet.**

## Quick check

| # | Do this | Expect |
|---|---|---|
| 1 | Start with the clip unplugged | `clip not connected`, BP still works |
| 2 | Plug it in, finger on | SpO₂ and HR within about 10 s |
| 3 | Take a BP reading | Cuff pressure updates, and the result matches the BIOS screen |
| 4 | Watch SpO₂ while the cuff inflates | Stays normal on the opposite hand |
| 5 | Cause a failed reading (loose cuff) | `FAILED, try again`. Note any `Unknown BIOS message` in `PROTOCOL.md`. |

## Next steps

- Send the readings to the touchscreen and triage logic (all values are in the `Vitals` struct)
- Replace the BIOS with our own pump, valve and MPRLS circuit. Only the BP part of the sketch should need to change.
- Add ECG electrodes to the SpO₂ clip

## Versions

| Version | Date | Who | What changed |
|---|---|---|---|
| v1 | 2026-12-25 | Arta | First combined SpO₂ + BP version |
