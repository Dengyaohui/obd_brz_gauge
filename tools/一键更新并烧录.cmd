@echo off
rem ===========================================================================
rem  Double-click entry point (Chinese filename) -> runs sync_and_flash.ps1
rem
rem  IMPORTANT: this file must stay PURE ASCII.
rem  cmd.exe reads .bat/.cmd using the system ANSI codepage (GBK on a Chinese
rem  Windows), so UTF-8 Chinese comments here get decoded wrong and their bytes
rem  end up being executed as commands. All Chinese text lives in the .ps1,
rem  which is UTF-8 with BOM and rendered correctly by PowerShell.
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
