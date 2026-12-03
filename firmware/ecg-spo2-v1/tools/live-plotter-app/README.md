# ECG-SpO2 Live Plotter desktop app (Windows)

Builds `../live_plot.py` into **ECG-SpO2 Live Plotter**, a normal Windows app with its own icon, desktop shortcut and Start-menu entry. No Python window or `.bat` file is needed to run it.

## Install

1. You need **Python 3** (python.org).
2. Double-click `build_and_install.bat`. It takes about a minute.
3. Open **ECG-SpO2 Live Plotter** from the desktop or Start menu.

Run it again after `live_plot.py` changes to update the app.

The app finds the ESP32 by itself and works with firmware v1.0 and v1.1. **Record** saves to `Documents\ECG-SpO2 Recordings`.

| File | What it is |
|---|---|
| `build_and_install.bat` | Builds with PyInstaller, installs to `%LOCALAPPDATA%\Programs\ECG-SpO2 Live Plotter`, adds the shortcuts |
| `icon.ico` | App icon |
