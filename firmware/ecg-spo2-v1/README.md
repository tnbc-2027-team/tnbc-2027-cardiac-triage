# ECG + SpO₂ firmware v1.1 (combined prototype)

The AD8232 ECG board and a MAX30102 SpO₂ sensor (in the finger clip) on one breadboard with one ESP32. The board streams raw ECG and raw red/IR signals plus SpO₂, heart rate and a sensor status flag, in one CSV line per sample. Leo v3 and the Live Plotter app both read that stream directly.

- **Works with:** `hardware/ecg-schematic-v1` (Rev A) and a MAX30102 board (MAXREFDES117#)
- **Status:** v1.1 written 2026-12-03. Compiles for ESP32 Dev Module (Arduino ESP32 core 3.3.10, SparkFun MAX3010x 1.1.2). v1.0 was tested on hardware (SpO₂ side verified with a finger; ECG not yet tested with electrodes on a person). **v1.1 still needs the 5-minute check below on the real board.**

## What's in here

| Path | What it is |
|---|---|
| `esp32-devkit/ecg_spo2_v1_esp32/ecg_spo2_v1_esp32.ino` | Sketch for the ESP32 Dev Module |
| `esp32-devkit/PINOUT.md` | Wiring for both sensors and the breadboard layout |
| `tools/live_plot.py` | Live plot of the last 5 s of ECG and PPG with SpO₂, HR and sensor status, plus a Record button |
| `tools/live-plotter-app/` | Builds `live_plot.py` into a Windows desktop app (**ECG-SpO2 Live Plotter**) |

The triage console that reads this device live is **Leo v3**: `software/triage-console-v3-leo/` (desktop app in `software/leo-desktop-app/`).

## How to run it

1. Wire both sensors using `esp32-devkit/PINOUT.md`.
2. In the Arduino IDE, install the **ESP32 board package** (Boards Manager → "esp32" by Espressif) and the library **"SparkFun MAX3010x Pulse and Proximity Sensor Library"** (Library Manager).
3. Open the `.ino`, pick **ESP32 Dev Module** and the port, and upload. Then close the Serial Monitor/Plotter (only one program can use the port).
4. Open one of:
   - **Leo Triage Console** (desktop app): press **Connect device**. HR, SpO₂ and rhythm update every 2 s and a reading is added to the priority queue every 30 s (or 10/60 s).
     Its **Live plot** tab shows the full-size ECG and pulse waves.
   - Or, without Leo: **ECG-SpO2 Live Plotter** (desktop app) or `python tools/live_plot.py`.
5. Put on the electrodes (RA, LA, RL) and a finger in the clip. SpO₂ and heart rate show up about 5–10 seconds later.

When electrodes are on a person, run the ESP32 from a battery or power bank, or from a laptop running on battery.

## Output format (don't break this)

One CSV line per ECG sample, 250 lines per second, 115200 baud:

```
ms,ECG,RED,IR,O2SAT,BPM,STATUS
1234,2051,98123,104550,98,72,0
```

| Column | Meaning | When it's 0 |
|---|---|---|
| `ms` | Sample time from the ECG sample count (4 ms steps). Restarts at 0 on reset. | — |
| `ECG` | Raw ECG reading, 1 to 4095 | `0` = an electrode is off |
| `RED`, `IR` | Latest raw MAX30102 readings (they update at 100 Hz, so values repeat 2–3 times) | Clip not connected |
| `O2SAT` | SpO₂ in % from the on-board SparkFun/Maxim algorithm, every second from the last 4 s | No finger, or not a clean reading yet |
| `BPM` | Heart rate from the finger pulse, same timing | Same as above |
| `STATUS` | `0` = all good. Otherwise the sum of: **1** ECG electrode off, **2** no finger, **4** SpO₂ clip not connected | — |

- Lines starting with `#` are messages (startup banner with the firmware version, clip connected/disconnected). Programs should skip them.
- The header line is repeated every 10 s, so a program that connects late still sees it.
- `O2SAT` and `BPM` are named that way on purpose: Leo treats columns named `SpO2`/`HR` as a table of finished vitals, but this is a raw recording that Leo analyses itself.
- **Rule for later changes:** don't rename, remove or reorder these columns. Add new ones at the end (e.g. `ECG_FILT` for a filtered ECG). Then the apps and old recordings keep working.

Leo works out HR and rhythm from the ECG beats and SpO₂ from the raw red/IR itself. It only falls back to `O2SAT`/`BPM` when it can't.

## Robustness (new in v1.1)

- **Starts without the SpO₂ clip.** ECG streams anyway with `STATUS` 4, and the board retries the clip every 2 s.
- **Clip hot-plugging.** Unplug the clip and `STATUS` goes to 4 within about a second. Plug it back in and it reconnects by itself (a `# SpO2 sensor connected` line appears).
- **Watchdog.** If the program ever freezes for 5 s, the ESP32 restarts itself. It also restarts if the ECG sampling task ever stops.
- **Version banner.** The first lines after a reset say which firmware is running.

## The 5-minute check (after every firmware or wiring change)

Run this with Leo or the Live Plotter open. If everything behaves, the change is safe.

| # | Do this | Expect |
|---|---|---|
| 1 | Unplug the SpO₂ clip, then reset or power up the ESP32 | Banner shows `v1.1.0`, ECG still streams, status says **SpO₂ clip not connected** |
| 2 | Plug the clip back in | Within 2 s: **SpO₂ clip connected**, **No finger** |
| 3 | Finger in the clip, keep still | Pulse wave appears; SpO₂ and HR show within ~10 s |
| 4 | Take the finger out, then put it back | **No finger**, then SpO₂/HR come back within ~10 s |
| 5 | Unplug the clip with the finger in, then replug | Status follows, no restart needed, ECG never stops |
| 6 | Electrodes on (RA, LA, RL), sit still | Clear heartbeats in the ECG; Leo shows a rhythm |
| 7 | Pull one electrode off, then put it back | **ECG electrode off**, then the trace comes back |
| 8 | Leave everything running for 10 minutes | No freezes, no restart messages, readings keep arriving in Leo |

## Recording data

With v1.1 you can record any time, no mode switch or re-upload:

- **In Leo:** press **Record to CSV**, then press it again to stop. The file goes to your Downloads folder.
- **In the Live Plotter:** press **Record**, then **Stop**. The app saves to `Documents\ECG-SpO2 Recordings`; the script saves to `tools/recordings/`.

Both save the full `ms,ECG,RED,IR,O2SAT,BPM,STATUS` file. Drop it on Leo's **Import sensor data** to get HR, rhythm and SpO₂ from it. Put recordings worth keeping in a `data/` folder here, named like `YYYY-MM-DD_ecg-spo2-v1.1_<who>_<what>.csv`.

## Adding signal processing later (team)

The sketch has two empty hooks where filters go:

- `processEcg(raw)`: today it returns the raw value. For example, a 60 Hz notch plus a 0.5–40 Hz band-pass.
- `processPpg(red, ir)`: today it changes nothing. For example, motion or ambient-light rejection.

Keep the raw columns as they are and print filtered values as **new columns at the end**. All settings (pins, rates, thresholds) are constants at the top of the sketch.

## How it works

- **ECG:** sampled at a fixed **250 Hz** by its own task on the ESP32's second core, so printing and reading the SpO₂ sensor can't throw off its timing.
- **SpO₂ sensor:** Red + IR, 100 samples per second. It stores samples in its own buffer and the main loop reads them in batches. Every second the loop checks that the sensor still answers (part ID `0x15`); if not, it marks it missing and keeps retrying.
- **On-board SpO₂ and heart rate:** the SparkFun/Maxim algorithm that comes with the library, on the last 4 seconds, recalculated every second. It's a simple, known algorithm; Leo's own analysis of the raw signals is the main source.

## Settings you might change

| Setting | Default | Change it when |
|---|---|---|
| `LED_BRIGHTNESS` | 60 | The pulse wave is tiny (raise it) or IR clips/flat-lines with a finger on (lower it) |
| `FINGER_IR_THRESHOLD` | 50000 | Status says **No finger** with a finger on, or the pulse wave jumps around with no finger |

## Troubleshooting

| Problem | Fix |
|---|---|
| Status always **SpO₂ clip not connected** | Check SDA/SCL aren't swapped, the clip is on 3V3, and grounds are connected |
| Garbage characters in the Serial Monitor | Set the baud rate to 115200 |
| ECG always 0 / **ECG electrode off** with electrodes on | An electrode is off or LO+/LO− is miswired |
| ECG flat or glitchy even with good electrodes | The AD8232's **SDN** may be floating. On some boards the tiny SDN pull-up resistor next to the SDN pin breaks off. Run a jumper from **SDN to the 3V3 rail** (never 5V). See `esp32-devkit/PINOUT.md`. |
| ECG is very noisy | Unplug the laptop charger, keep leads short and still, check the electrodes are stuck down |
| SpO₂/HR stay empty | Keep the finger still for 10 s with light, steady pressure. Then tune `LED_BRIGHTNESS` and `FINGER_IR_THRESHOLD`. |
| Leo says **No data from the device yet** | Press EN/RST on the ESP32, or unplug and replug the USB cable |
| Leo or the plotter can't open the port | Close the Arduino Serial Monitor/Plotter and the other app. Only one program can use the port. |
| The AD8232 board died | It's a 3.3 V-only chip. Check nothing goes to the ESP32's **5V** pin (right next to 3V3), and that 3V3 and GND aren't shorted, before plugging in a new board. |

## Versions

Don't edit a version once it's been used to record data you're keeping. Copy it to a new folder instead.

| Version | Date | Who | What changed |
|---|---|---|---|
| v1.0 | 2026-11-24 | Arta | First combined version: ECG at a fixed 250 Hz and MAX30102 on one ESP32. Live view or recording mode (`CSV_OUTPUT`). |
| v1.1 | 2026-12-03 | Arta | One output format with raw signals, SpO₂/HR and a status flag (no mode switch). Starts without the clip, clip hot-plugging, watchdog, version banner, processing hooks for later filters. |
