# Leo: Cardiac Triage Console v3

Leo v3 reads the ECG + SpO₂ device **live over USB** and keeps the priority queue up to date by itself. No CSV step, no Python, no internet. Everything from v2 (`../triage-console-v2-leo/`, unchanged) is still here: file import, manual entry, ECG and PPG analysis, and the scoring guide. The scoring rules are identical.

Prototype only, not for clinical use.

## Run it

- **Desktop app (recommended):** install **Leo Triage Console** with `../leo-desktop-app/build_and_install.bat`, then open it from the desktop or Start menu. It opens in its own window and serves Leo from your computer only (`http://127.0.0.1:8737`).
- **Browser:** open `index.html` in Chrome or Edge. File import works anywhere. The live USB connection needs Chrome or Edge, and works most reliably in the desktop app.

The queue is saved in the app (or browser). The first time, v3 copies over any patients saved by v2 in the same browser.

## Live device

Needs the ESP32 running **firmware v1.1** (`firmware/ecg-spo2-v1`). It also reads v1.0 in recording mode (`CSV_OUTPUT = true`).

1. Plug the ESP32 in with USB and close the Arduino Serial Monitor/Plotter and the Live Plotter app (only one program can use the port).
2. Press **Connect device** and pick the ESP32's port (usually "CP210x" or "USB Serial"). Leo remembers it and reconnects by itself next time, including when the cable is unplugged and plugged back in.
3. The **Live device** panel shows:
   - **Status chips:** ECG electrodes on/off, SpO₂ clip connected or not, finger on/off (from the firmware's `STATUS` column).
   - **HR, SpO₂ and ECG rhythm,** recalculated every 2 s from the last 10 s of signal.
   - **The last 5 s of ECG and pulse wave.**
4. Every 30 s (or 10/60 s) the current vitals are added to the queue as a reading for the patient in **Patient ID** (default "Live patient"), so the trend rules work. Change the Patient ID to move on to the next patient.
5. **Live plot tab:** the full-size view (what the separate Live Plotter app used to do). Large ECG and pulse waves with a 1 s grid, a 5/10/20 s window, Pause, plus the same numbers, status chips, Connect and Record buttons. It uses the same connection, so readings keep going into the queue while you watch.
6. **Record to CSV** saves the raw stream (`ms,ECG,RED,IR,O2SAT,BPM,STATUS`) to your Downloads folder. Drop the file on **Import sensor data** later to re-analyse it.

**ECG filter:** device ECG is filtered before analysis and on screen: a 60 Hz notch for mains hum, then a 0.5–40 Hz band-pass for baseline drift and muscle noise (2nd-order Butterworth). Analysis uses the zero-phase version (forward + backward); the live plot uses the same filters sample by sample. Untick **Filter ECG** on the Live plot tab to see the raw signal. If the raw ECG keeps hitting the top or bottom of its range (hum so strong the signal clips), Leo says so. Unplug the laptop charger and keep the leads away from power cords: no filter can recover a clipped signal.

**How the live vitals are worked out:** the same analysis as file import, run on the last 10 s.
- **HR and rhythm** from the ECG R-peaks; the PPG pulse rate if the electrodes are off.
- **SpO₂** from raw red/IR (ratio of ratios, uncalibrated).
- If Leo can't get a value from the raw signals, it uses the firmware's own `O2SAT`/`BPM`.

Blood pressure isn't measured, so it shows as "not measured" and scores 0.

## Files it accepts

Same as v2, plus:
- **Firmware v1.1 recordings** (`ms,ECG,RED,IR,O2SAT,BPM,STATUS`, from Leo's Record button or the Live Plotter): treated as a raw recording. Leo works out HR, rhythm and SpO₂ itself.
- Lines starting with `#` (firmware messages) are skipped.
- A file with a raw `IR` column is always read as a raw recording, even if it also has SpO₂/HR-like columns.

## Tested with

Simulated device streams fed into the live panel in headless Chrome. There's no USB device in the test, so the Web Serial connection itself still needs testing on the real board.

| Stream | Result |
|---|---|
| 20 s normal (HR 72, R = 0.50 → SpO₂ 98.8%) | HR 72, SpO₂ 99%, rhythm normal; added to the queue automatically as a LOW patient |
| 12 s with the SpO₂ clip unplugged (`STATUS` 4) | HR 72 and rhythm from the ECG; chips show "SpO₂ clip not connected", "No finger" |
| 12 s with the ECG electrodes off (`STATUS` 1) | HR 72 and SpO₂ 99% from the finger sensor; note says the rhythm wasn't measured |
| 30 s v1.1 recording (HR 110) imported as a file | Read as a raw recording: HR 110, SpO₂ 99% |
| Record → Stop → re-import | 18.8 s file saved with the 7-column header; re-import gives HR 72, SpO₂ 99% |

## Versions

| Version | Date | What changed |
|---|---|---|
| v1 | 2026-11 | `../triage-console/`: manual entry, ECG and PPG analysis, scoring guide (Shaina) |
| v2 "Leo" | 2026-11-28 | `../triage-console-v2-leo/`: file import as the main tab, SpO₂ from red/IR, turquoise colours |
| v3 "Leo" | 2026-12-03 (filter 2026-12-04) | Live device panel (Web Serial): status chips, live HR/SpO₂/rhythm, waveforms, automatic readings, Record to CSV. Live plot tab (replaces the separate plotter app). Desktop app. Reads firmware v1.1 files. |
