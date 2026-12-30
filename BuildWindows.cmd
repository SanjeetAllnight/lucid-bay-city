@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0scripts\BuildWindows.ps1"
set "result=%errorlevel%"
if not "%result%"=="0" echo Build stopped. See the message above and WINDOWS.md for help.
pause
exit /b %result%
