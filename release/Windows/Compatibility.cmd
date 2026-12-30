@echo off
setlocal
cd /d "%~dp0"
if not exist "LUCID.exe" goto missing
if not exist "LUCID\Binaries\Win64\LUCID-Win64-Shipping.exe" goto missing
if not exist "LUCID\Content\Paks\global.utoc" goto missing
start "" "LUCID.exe" -dx11 -BayLight -windowed -ResX=1280 -ResY=720 -NoSplash
exit /b 0
:missing
echo Extract the whole game first. Keep LUCID.exe, Engine and LUCID together.
pause
exit /b 1
