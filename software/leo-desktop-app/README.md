# Leo desktop app (Windows)

Turns `../triage-console-v3-leo/index.html` into **Leo Triage Console**, a normal Windows app with its own icon, window, desktop shortcut and Start-menu entry.

## Install

1. You need **Python 3** (python.org) and **Microsoft Edge** (built into Windows) or Google Chrome.
2. Double-click `build_and_install.bat`. It takes about a minute.
3. Open **Leo Triage Console** from the desktop or Start menu.

Run it again after Leo changes to update the app. The saved patient queue is kept.

## How it works

`leo_app.py` (built into an `.exe` with PyInstaller):
- **Serves Leo from your computer only,** at `http://127.0.0.1:8737`. Nothing goes online.
- **Opens it in its own Edge app window,** with Leo's own browser profile in `%LOCALAPPDATA%\Leo Triage Console`. Closing the window stops it.

Serving Leo from `127.0.0.1` (not opening the file directly) is what lets Leo use the USB connection (Web Serial) and remember the device and the queue between sessions. The port number is fixed on purpose: the saved queue belongs to that address.

## Files

| File | What it is |
|---|---|
| `leo_app.py` | The launcher |
| `leo.ico` | App icon |
| `build_and_install.bat` | Copies Leo's `index.html` into `web/`, builds the app, installs it to `%LOCALAPPDATA%\Programs\Leo Triage Console` and adds the shortcuts |

`web/` and `build/` are created by the build and aren't committed.
