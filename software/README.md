# Software

Code that runs on a computer, not the device: data logging, accuracy analysis against reference instruments, and any display or UI.

Add a short note here on how to run your tool when you add one.

## Cardiac Triage Console (prototype)

`triage-console/` holds the ECG and PPG triage prototype, built by Shaina (software lead).
To run it, open `triage-console/index.html` in any browser. No install needed.
See `triage-console/README.md` for the detectors, sample data, and the Python and MATLAB versions.

## Leo: Cardiac Triage Console v2

`triage-console-v2-leo/` is version 2, named Leo. It looks and works like V1, but its main tab imports data files (sensor recordings, ECG or PPG CSVs, or vitals tables) and scores them in the priority queue. Manual entry is on its own tab. Open `triage-console-v2-leo/index.html` in a browser. See `triage-console-v2-leo/README.md` for the accepted files and how a file becomes a priority.

## Leo: Cardiac Triage Console v3 (live device)

`triage-console-v3-leo/` adds a **Live device** panel to Leo: plug in the ESP32 (firmware v1.1), press **Connect device**, and HR, SpO₂ and rhythm update live and go into the priority queue automatically. It can also record the raw stream to CSV. Everything from v2 is still there. Install it as a desktop app with `leo-desktop-app/build_and_install.bat`. See `triage-console-v3-leo/README.md`.

## Test data

- `test-data/spo2-synthetic/`: **made-up** SpO₂ and heart rate scenarios (healthy, hypoxemia, critical, deteriorating, bradycardia, finger dropout, motion spikes) for testing triage logic. Not real sensor data. See its README.
- Real ECG recorded with our own board is in `firmware/ecg-v1/data/`. The CSVs load straight into the triage console.
