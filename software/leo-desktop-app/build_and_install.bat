@echo off
rem Builds the "Leo Triage Console" desktop app from software\triage-console-v3-leo\index.html
rem and installs it (Start menu + desktop shortcut). Needs Python 3 and Microsoft Edge or Chrome.
cd /d "%~dp0"
set "APP=Leo Triage Console"
if not exist web mkdir web
copy /y "..\triage-console-v3-leo\index.html" "web\index.html" >nul || goto :fail
py -3 -m pip install --upgrade pyinstaller || goto :fail
py -3 -m PyInstaller --noconfirm --clean --windowed --onedir --name "%APP%" --icon "%~dp0leo.ico" ^
  --add-data "%~dp0web;web" --distpath build\dist --workpath build\work --specpath build "%~dp0leo_app.py" || goto :fail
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
