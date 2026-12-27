@echo off
setlocal EnableExtensions EnableDelayedExpansion
pushd "%~dp0\.."
set "ROOT=%CD%"

REM --- Логирование ---
set "LOG=%ROOT%\build_release.log"
echo [%DATE% %TIME%] Starting release packaging... > "%LOG%"

REM --- 1. Чтение версии с проверкой ---
call "%~dp0_version.cmd"
if errorlevel 1 (
    echo ERROR: _version.cmd failed. See %LOG%
    exit /b 1
)
if not defined VER (
    echo ERROR: VER is not defined after _version.cmd
    exit /b 1
)
echo [%DATE% %TIME%] Version: %VER% >> "%LOG%"

set "EXE=build\Release\Dynamic Island Lux.exe"
set "PORTABLE=DynamicIslandLux-Portable-%VER%.exe"
set "OUT=dist\v%VER%"
set "INSTALLER_NAME=DynamicIslandLux-%VER%.exe"

REM --- 2. Проверка исходного exe ---
if not exist "%EXE%" (
    echo ERROR: Build Release first: app\build.bat
    echo ERROR: Missing %EXE% >> "%LOG%"
    exit /b 1
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0_check-version.ps1" -Path "%EXE%" -Expected "%VER%"
if errorlevel 1 exit /b 1

REM --- 3. Безопасная очистка выходной директории ---
set "FILES_TO_COPY=LICENSE LICENSE-MIT NOTICE INSTALL.txt PRIVACY.md RELEASE_NOTES.md"
for %%F in (%FILES_TO_COPY%) do (
    if not exist "%%F" (
        echo ERROR: Required file %%F not found.
        echo ERROR: Missing %%F >> "%LOG%"
        exit /b 1
    )
)
if not defined OUT (
    echo ERROR: OUT is not defined. Aborting to prevent data loss.
    exit /b 1
)
if exist "%OUT%" if defined LUX_NEW_RELEASE (
    echo ERROR: Refusing to replace existing release %OUT%
    exit /b 1
)
if exist "%OUT%" (
    echo [%DATE% %TIME%] Removing old %OUT% >> "%LOG%"
    rmdir /S /Q "%OUT%"
)
mkdir "%OUT%" 2>nul
if not exist "%OUT%" (
    echo ERROR: Could not create %OUT%
    exit /b 1
)

REM --- 3b. Authenticode (optional; required only when LUX_SIGN_REQUIRED=1) ---
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0_sign.ps1" -Path "%EXE%"
set "SIGN_RC=%ERRORLEVEL%"
if %SIGN_RC% GEQ 3 exit /b %SIGN_RC%
if %SIGN_RC% EQU 1 exit /b 1

REM --- 4. Копирование файлов с проверкой ---
for %%F in (%FILES_TO_COPY%) do (
    copy /Y "%%F" "%OUT%\%%F" >nul
    if errorlevel 1 exit /b 1
)
copy /Y "%EXE%" "%OUT%\%PORTABLE%" >nul
if not exist "%OUT%\%PORTABLE%" (
    echo ERROR: Failed to copy portable exe
    exit /b 1
)

REM --- 5. Хеширование ---
call "%~dp0_sha256.cmd" "%OUT%\%PORTABLE%"
if errorlevel 1 (
    echo ERROR: SHA256 calculation failed
    exit /b 1
)
> "%OUT%\SHA256SUMS.txt" echo %SHA256_HEX%  %PORTABLE%
if not exist "%OUT%\SHA256SUMS.txt" (
    echo ERROR: could not write SHA256SUMS.txt
    exit /b 1
)

REM --- 6. Verify the portable copy before packaging the installer ---
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0_check-version.ps1" -Path "%OUT%\%PORTABLE%" -Expected "%VER%"
if errorlevel 1 exit /b 1

REM --- 7. Сборка инсталлятора ---
echo.
echo Building installer...
if not exist "scripts\make-installer.bat" (
    echo WARNING: scripts\make-installer.bat not found. Skipping installer.
    set "INST_RC=1"
) else (
    call scripts\make-installer.bat
    set "INST_RC=!ERRORLEVEL!"
)

if not "%INST_RC%"=="0" (
    if defined LUX_REQUIRE_INSTALLER (
        echo ERROR: installer is required for release ^(exit %INST_RC%^)
        echo ERROR: Installer required but failed >> "%LOG%"
        exit /b %INST_RC%
    )
    if exist "%OUT%\%INSTALLER_NAME%" (
        echo WARNING: installer exists but post-steps failed ^(exit %INST_RC%^) - check SHA256SUMS
        echo WARNING: Installer post-steps failed >> "%LOG%"
        exit /b %INST_RC%
    )
    echo NOTE: installer skipped ^(ISCC missing or compile failed^) - portable assets still OK
)

if defined LUX_REQUIRE_INSTALLER (
    if not exist "%OUT%\%INSTALLER_NAME%" (
        echo ERROR: installer missing from %OUT%
        exit /b 1
    )
)

REM --- 8. Итог ---
echo.
echo Assets in %OUT%:
dir /b "%OUT%"
echo.
echo SHA256SUMS.txt:
type "%OUT%\SHA256SUMS.txt"
echo.
echo OK - assets ready in %OUT%
echo [%DATE% %TIME%] SUCCESS >> "%LOG%"
popd
exit /b 0
