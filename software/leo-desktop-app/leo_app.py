"""
Leo desktop app launcher (TMU BioDesign).

Serves Leo from this computer only (http://127.0.0.1:8737, nothing goes online) and opens it
in its own Microsoft Edge (or Chrome) app window. Serving from localhost is what lets Leo
use the USB connection (Web Serial) and keep the patient queue between sessions.
The server stops by itself about 3 minutes after the last Leo window closes
(open Leo pages check in every 15 s). It doesn't depend on one Edge process, because Edge
may hand a new window to an Edge that's already running.
"""
import functools
import http.server
import os
import socket
import subprocess
import sys
import threading
import time

PORT = 8737   # fixed: the saved queue belongs to this address
HOST = "127.0.0.1"
URL = f"http://{HOST}:{PORT}/index.html"
BASE = getattr(sys, "_MEIPASS", os.path.dirname(os.path.abspath(__file__)))
WEB = os.path.join(BASE, "web")
IDLE_EXIT_S = 180          # stop this long after the last check-in from a Leo window
last_ping = time.time()
PROFILE = os.path.join(os.environ.get("LOCALAPPDATA", os.path.expanduser("~")), "Leo Triage Console", "window-profile")

BROWSERS = [
    r"%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe",
    r"%ProgramFiles%\Microsoft\Edge\Application\msedge.exe",
    r"%LOCALAPPDATA%\Microsoft\Edge\Application\msedge.exe",
    r"%ProgramFiles%\Google\Chrome\Application\chrome.exe",
    r"%ProgramFiles(x86)%\Google\Chrome\Application\chrome.exe",
    r"%LOCALAPPDATA%\Google\Chrome\Application\chrome.exe",
]


def find_browser():
    for p in BROWSERS:
        p = os.path.expandvars(p)
        if os.path.exists(p):
            return p
    return None


def already_running():
    with socket.socket() as s:
        s.settimeout(0.3)
        return s.connect_ex((HOST, PORT)) == 0


class QuietHandler(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        global last_ping
        if self.path.startswith("/ping"):
            last_ping = time.time()
            self.send_response(204)
            self.end_headers()
            return
        super().do_GET()

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()


def open_window(browser):
    os.makedirs(PROFILE, exist_ok=True)
    return subprocess.Popen([
        browser, f"--app={URL}", f"--user-data-dir={PROFILE}",
        "--no-first-run", "--no-default-browser-check", "--window-size=1400,950",
    ])


def message(text):
    try:
        import ctypes
        ctypes.windll.user32.MessageBoxW(None, text, "Leo Triage Console", 0x40)
    except Exception:
        print(text)


def main():
    browser = find_browser()
    if browser is None:
        message("Leo needs Microsoft Edge or Google Chrome to run. Please install one of them.")
        return
    if already_running():          # Leo is already open: just bring up another window
        open_window(browser)
        return
    server = http.server.ThreadingHTTPServer((HOST, PORT), functools.partial(QuietHandler, directory=WEB))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    open_window(browser)
    while time.time() - last_ping < IDLE_EXIT_S:   # Leo windows check in every 15 s
        time.sleep(5)
    server.shutdown()


if __name__ == "__main__":
    main()
