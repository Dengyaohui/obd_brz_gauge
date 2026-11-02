@echo off
rem ===========================================================================
rem  ASCII-named alias of the Chinese .cmd - identical behaviour.
rem  Keep this file PURE ASCII (see the note in the Chinese-named wrapper).
rem ===========================================================================
chcp 65001 >nul
setlocal

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0sync_and_flash.ps1" %*
set EXITCODE=%ERRORLEVEL%

echo.
if %EXITCODE% neq 0 (
    echo [FAILED] exit code %EXITCODE% - please screenshot the messages above.
) else (
    echo [OK] Done. You can unplug the board now.
)
echo.
pause
endlocal
