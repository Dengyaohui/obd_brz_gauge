@echo off
rem ===========================================================================
rem  Double-click entry point for the Waveshare ESP32-S3-Touch-LCD-1.85C board.
rem
rem  Does everything in one go:
rem     1) pins the hardware config to "1.85C" (touch shares the TCA9554 I2C bus)
rem     2) pulls the latest code, builds it and flashes the board
rem
rem  Uses the same sync_and_flash.ps1 as the normal updater, so -NoFlash /
rem  -NoPull / -Port still work:  update_and_flash_185c.cmd -Port COM5
rem
rem  IMPORTANT: this file must stay PURE ASCII.
rem  cmd.exe reads .bat/.cmd with the system ANSI codepage (GBK on Chinese
rem  Windows); UTF-8 Chinese comments get decoded wrong and their bytes are
rem  executed as commands. All Chinese text lives in the .ps1 files (UTF-8+BOM).
rem ===========================================================================
chcp 65001 >nul
setlocal

set HERE=%~dp0

echo.
echo [1/2] Setting hardware profile to 1.85C ...
powershell -NoProfile -ExecutionPolicy Bypass -File "%HERE%set_hw_version.ps1" 1.85C
if errorlevel 1 (
    echo.
    echo [FAILED] Could not set the hardware profile. Screenshot the messages above.
    echo.
    pause
    endlocal
    exit /b 1
)

echo.
echo [2/2] Pull latest code, build and flash ...
powershell -NoProfile -ExecutionPolicy Bypass -File "%HERE%sync_and_flash.ps1" %*
set EXITCODE=%ERRORLEVEL%

echo.
if %EXITCODE% neq 0 (
    echo [FAILED] exit code %EXITCODE% - please screenshot the messages above.
) else (
    echo [OK] Done. Unplug the board, plug it into the car, turn the key to ON,
    echo      wait 40 seconds, then look at the screen.
)
echo.
pause
endlocal
exit /b %EXITCODE%
