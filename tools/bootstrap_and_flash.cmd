@echo off
rem ===========================================================================
rem  Bootstrap: clone (or update) the firmware repo, then build and flash it.
rem
rem  Use case: hand THIS SINGLE FILE to someone who has never cloned the repo.
rem  Double-click -> it clones the repo into %USERPROFILE%\obd_brz_gauge and
rem  runs the normal updater from there. Nothing else needs to be sent.
rem
rem  Prerequisites on the target PC (checked below, with clear messages):
rem    1. Git for Windows
rem    2. ESP-IDF v5.5.3  (one-time ~1 hour; see docs/AI_SETUP_GUIDE.md)
rem    3. The board plugged in with a DATA usb cable
rem
rem  IMPORTANT: keep this file PURE ASCII. cmd.exe reads .cmd/.bat with the
rem  system ANSI codepage (GBK on Chinese Windows); UTF-8 Chinese here would be
rem  decoded wrong and its bytes executed as commands. All Chinese output comes
rem  from the .ps1 files, which are UTF-8 with BOM.
rem ===========================================================================
chcp 65001 >nul
setlocal EnableDelayedExpansion

rem ---- Configuration --------------------------------------------------------
set "REPO_URL=https://github.com/Dengyaohui/obd_brz_gauge.git"
set "REPO_DIR=%USERPROFILE%\obd_brz_gauge"
rem ---------------------------------------------------------------------------

echo.
echo ============================================================
echo   OBD Gauge - one-click setup and flash
echo ============================================================
echo.

rem ---- 1. Git present? ------------------------------------------------------
where git >nul 2>nul
if errorlevel 1 (
    echo [X] Git is not installed.
    echo.
    echo     Install it from https://git-scm.com/download/win
    echo     ^(all defaults are fine^), then run this file again.
    echo.
    pause
    exit /b 1
)
for /f "tokens=3" %%v in ('git --version') do echo [OK] Git %%v

rem ---- 2. ESP-IDF present? (best effort; the updater reports details) -------
set "IDF_FOUND="
if exist "%USERPROFILE%\esp\esp-idf\export.ps1"       set "IDF_FOUND=%USERPROFILE%\esp\esp-idf\export.ps1"
if not defined IDF_FOUND if defined IDF_PATH          if exist "%IDF_PATH%\export.ps1" set "IDF_FOUND=%IDF_PATH%\export.ps1"
if not defined IDF_FOUND if exist "C:\Espressif\tools" (
    for /r "C:\Espressif\tools" %%p in (Microsoft.v*.PowerShell_profile.ps1) do (
        if exist "%%p" set "IDF_FOUND=%%p"
    )
)
if defined IDF_FOUND (
    echo [OK] ESP-IDF found
) else (
    echo [!] ESP-IDF was not found on this PC.
    echo.
    echo     ESP-IDF is the ~4 GB toolchain that compiles the firmware.
    echo     It has to be installed ONCE. Two ways:
    echo.
    echo       a^) Let the AI assistant do it - follow docs/AI_SETUP_GUIDE.md
    echo       b^) Or install it yourself - follow docs/BEGINNER_GUIDE.md
    echo.
    echo     The code download below will still run, but building will fail
    echo     until ESP-IDF is installed.
    echo.
)

rem ---- 3. Clone or update ---------------------------------------------------
if exist "%REPO_DIR%\.git" (
    echo.
    echo [1/2] Updating existing copy: %REPO_DIR%
    pushd "%REPO_DIR%"
    git pull --ff-only
    set "PULL_RC=!errorlevel!"
    popd
    if not "!PULL_RC!"=="0" (
        echo.
        echo [X] Update failed ^(exit !PULL_RC!^).
        echo     If this says "diverged" or "conflict", the local copy has been
        echo     modified. Rename or delete this folder and run the file again:
        echo         %REPO_DIR%
        echo.
        pause
        exit /b 1
    )
) else (
    echo.
    echo [1/2] Downloading the code for the first time...
    echo       Target: %REPO_DIR%
    echo       A browser window may open - sign in to GitHub and allow access.
    git clone "%REPO_URL%" "%REPO_DIR%"
    if errorlevel 1 (
        echo.
        echo [X] Download failed.
        echo     1^) Make sure the GitHub invitation was accepted
        echo        ^(check the email, or open the repo page in a browser^)
        echo     2^) Check the network / VPN, then try again
        echo.
        pause
        exit /b 1
    )
)
echo [OK] Code is up to date.

rem ---- 4. Build and flash via the repo's own updater ------------------------
echo.
echo [2/2] Building and flashing... ^(first build can take 10+ minutes^)
echo.
pushd "%REPO_DIR%"
powershell -NoProfile -ExecutionPolicy Bypass -File "%REPO_DIR%\tools\sync_and_flash.ps1" -NoPull
set "FLASH_RC=!errorlevel!"
popd

echo.
echo ============================================================
if not "!FLASH_RC!"=="0" (
    echo   [FAILED] exit code !FLASH_RC!
    echo   Screenshot the messages above and send them to the author.
) else (
    echo   [OK] Firmware flashed.
    echo.
    echo   Next: unplug the board, plug it into the car's OBD port,
    echo         turn the key to ON, wait 40 seconds, then look at the
    echo         screen.
)
echo ============================================================
echo.
echo   Future updates: just double-click
echo     %REPO_DIR%\tools\update_and_flash.cmd
echo.
pause
endlocal
exit /b %FLASH_RC%
