@echo off
rem Builds tools\live_plot.py into the "ECG-SpO2 Live Plotter" desktop app and installs it
rem (Start menu + desktop shortcut). Needs Python 3 on this computer. Takes about a minute.
cd /d "%~dp0"
set "APP=ECG-SpO2 Live Plotter"
py -3 -m pip install --upgrade pyinstaller pyserial matplotlib || goto :fail
py -3 -m PyInstaller --noconfirm --clean --windowed --onedir --name "%APP%" --icon "%~dp0icon.ico" ^
  --distpath build\dist --workpath build\work --specpath build "%~dp0..\live_plot.py" || goto :fail
set "DEST=%LOCALAPPDATA%\Programs\%APP%"
if exist "%DEST%" rmdir /s /q "%DEST%"
xcopy /e /i /q "build\dist\%APP%" "%DEST%" >nul || goto :fail
powershell -NoProfile -Command "$s=New-Object -ComObject WScript.Shell; foreach($d in @([Environment]::GetFolderPath('Desktop'),[Environment]::GetFolderPath('Programs'))){ $l=$s.CreateShortcut((Join-Path $d '%APP%.lnk')); $l.TargetPath='%DEST%\%APP%.exe'; $l.WorkingDirectory='%DEST%'; $l.Save() }"
echo.
echo Installed "%APP%". Open it from the desktop or the Start menu.
pause
exit /b 0
:fail
echo Build failed. Scroll up for the error.
pause
exit /b 1
