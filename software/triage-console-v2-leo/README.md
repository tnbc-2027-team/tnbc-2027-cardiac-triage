# Leo: Cardiac Triage Console v2

Leo is version 2 of the triage console in `../triage-console/` (V1, unchanged). It looks and works the same as V1, with three changes:

- **The main tab imports data files.** On the **Triage** tab, choose or drag in CSV files from the sensors, and each one becomes a scored patient in the priority queue.
- **Manual entry is optional.** V1's form lives on its own **Manual entry** tab, with the same queue next to it.
- **New colours.** Turquoise accent with cool grey-blue backgrounds, instead of V1's orange and brown.

The ECG analysis, PPG analysis and Scoring guide tabs are the same as V1. The scoring rules are identical.

Prototype only, not for clinical use.

## Run it

Open `index.html` in a browser. It's one self-contained file, so it works offline with nothing to install. Leo saves its queue separately from V1, so they don't overwrite each other.

## Files it accepts

| File | Example columns | What Leo gets from it |
|---|---|---|
| Sensor recording from `firmware/ecg-spo2-v1` (recording mode) | `ms,ECG,RED,IR` | Heart rate and rhythm from the ECG, SpO₂ from red/IR, pulse rate from IR |
| ECG only | `ECG`, `II` or `MLII` (plus an optional time column) | Heart rate and rhythm |
| PPG only | `PLETH`, `PPG` or `IR`, plus `RED` for SpO₂ | Pulse rate, and SpO₂ if `RED` is there |
| Vitals table | `spo2`, `hr`, optional `sys`, `dia`, `ecg`, `patient`, `time_s`, `signal_ok` | One reading per row (or per step), grouped by patient |

- **Patient ID:** taken from the box on the Triage tab, a `patient` column, or else the file name. Importing the same ID again adds a new reading, which drives the trend rules.
- **Sampling rate:** read from a time column (`ms`, `time`, `t`…). Files without one, like the ECG v1 Uno recordings, use the rate in the box. The Uno recordings were roughly 3,000 Hz.
- **Blood pressure:** the sensors don't measure it yet. Type it into the optional boxes before importing, or include `sys` and `dia` columns in a vitals table.
- **Vitals tables:** choose a reading every 30 s, every 10 s, every row, or only the last row. Tick **Play back live** to add them one per second and watch a patient change.

## How a file becomes a priority

1. **Work out each vital from the file.**
   - **Heart rate** comes from the ECG R-peaks (median beat-to-beat interval), using the same detector as the ECG analysis tab. Without a usable ECG, it comes from the PPG pulse rate. If both are there and disagree by more than 15%, HR is marked poor signal.
   - **ECG rhythm** uses the ECG tab's automatic rule (RR variation, beat shapes, rate) to give normal, moderate or bad.
   - **SpO₂** comes from the ratio of ratios, R = (AC_red / DC_red) / (AC_IR / DC_IR), over 4-second windows. Leo takes the median R and applies SpO₂ = −45.06·R² + 30.354·R + 94.845, the curve the MAX30102 reference code uses. **Not calibrated yet.** Before trusting it, compare it with a store-bought oximeter.
   - **Clean-up:** where the electrodes were off (ECG = 0) or there was no finger (IR below 50,000), Leo uses the longest clean stretch of the recording.
2. **Score each vital 0–3** with V1's thresholds (NEWS2-based). A vital that isn't in the file is shown as "not measured" and scores 0.
3. **Set the priority.** It's **HIGH** if any vital scores 3 or the total is 7+, **MEDIUM** if the total is 5–6, and otherwise **LOW**.
4. **Apply the trend rules.** If the score rises by 2+ since the patient's previous reading, the patient goes up one level and is marked Deteriorating.

**Limitation:** with only SpO₂ and HR (no BP, no ECG), a patient can still reach HIGH through a single critical vital. But they can't build up a MEDIUM or HIGH total as easily as with all four vitals.

## Tested with

| File | Result |
|---|---|
| Generated sensor recording (70 bpm, R = 0.50, first 5 s with electrodes off) | HR 70, rhythm normal, SpO₂ 99% (expected 98.8), electrodes-off section skipped |
| `software/test-data/spo2-synthetic/all_patients_combined.csv` | 7 patients. C and D end HIGH, F's dropout rows skipped |
| `firmware/ecg-v1/data/` Uno recordings at an assumed 3,000 Hz | Normal: HR 102, moderate. 60 Hz noise: HR 96, moderate. Motion: HR 174, bad. The sampling rate is only an estimate, so these heart rates are rough |

## Versions

| Version | Date | What changed |
|---|---|---|
| v1 | 2026-11 | `../triage-console/`: manual entry, ECG and PPG analysis, scoring guide (Shaina) |
| v2 "Leo" | 2026-11-28 | File import as the main tab, manual entry moved to its own tab, SpO₂ from red/IR, "not measured" vitals, turquoise colours |
