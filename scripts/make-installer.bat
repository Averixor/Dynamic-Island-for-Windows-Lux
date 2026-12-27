@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0\.."

call "%~dp0_version.cmd"
if errorlevel 1 exit /b 1

set EXE=build\Release\Dynamic Island Lux.exe
set ISS=installer\DynamicIslandLux.iss
set INSTALLER=DynamicIslandLux-%VER%.exe
set OUT=dist\v%VER%\%INSTALLER%

if not exist "%EXE%" (
  echo Release exe missing - building first...
  call app\build.bat
  if errorlevel 1 exit /b 1
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0_check-version.ps1" -Path "%EXE%" -Expected "%VER%"
if errorlevel 1 exit /b 1

if not exist "%ISS%" (
  echo Missing %ISS%
  exit /b 1
)

set ISCC=
if exist "%LocalAppData%\Programs\Inno Setup 7\ISCC.exe" set "ISCC=%LocalAppData%\Programs\Inno Setup 7\ISCC.exe"
if exist "%ProgramFiles%\Inno Setup 7\ISCC.exe" set "ISCC=%ProgramFiles%\Inno Setup 7\ISCC.exe"
if exist "%ProgramFiles(x86)%\Inno Setup 7\ISCC.exe" set "ISCC=%ProgramFiles(x86)%\Inno Setup 7\ISCC.exe"
if exist "%LocalAppData%\Programs\Inno Setup 6\ISCC.exe" set "ISCC=%LocalAppData%\Programs\Inno Setup 6\ISCC.exe"
if exist "%ProgramFiles%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles%\Inno Setup 6\ISCC.exe"
if exist "%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
where iscc >nul 2>&1 && for /f "delims=" %%I in ('where iscc') do if not defined ISCC set "ISCC=%%I"

if not defined ISCC (
  echo Inno Setup compiler ^(ISCC.exe^) not found.
  echo Install with:
  echo   winget install --id JRSoftware.InnoSetup.7 -e --accept-package-agreements --accept-source-agreements
  echo Or: winget install --id JRSoftware.InnoSetup -e --accept-package-agreements --accept-source-agreements
  exit /b 2
)

if not exist "dist\v%VER%" mkdir "dist\v%VER%"

echo Using ISCC: %ISCC%
echo Version: %VER%

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0_sign.ps1" -Path "%EXE%"
set "SIGN_RC=%ERRORLEVEL%"
if %SIGN_RC% GEQ 3 exit /b %SIGN_RC%
if %SIGN_RC% EQU 1 exit /b 1

if %SIGN_RC% EQU 0 (
  "%ISCC%" "/DMyAppVersion=%VER%" "/DLUX_SIGN" "/Sluxsign=powershell.exe -NoProfile -ExecutionPolicy Bypass -File $q%~dp0_sign.ps1$q -Path $q$f$q" "%ISS%"
) else (
  "%ISCC%" "/DMyAppVersion=%VER%" "%ISS%"
)
if errorlevel 1 (
  echo FAILED: Inno Setup compile
  exit /b %ERRORLEVEL%
)

if not exist "%OUT%" (
  echo FAILED: expected output missing: %OUT%
  exit /b 1
)

REM Hash via .NET SHA256 (Get-FileHash is missing in some PowerShell hosts).
call "%~dp0_sha256.cmd" "%OUT%"
if errorlevel 1 (
  echo FAILED: SHA256 of installer exe
  exit /b 1
)
set "SUMS=dist\v%VER%\SHA256SUMS.txt"
set "SETUP_LINE=%SHA256_HEX%  %INSTALLER%"
set "PORTABLE=DynamicIslandLux-Portable-%VER%.exe"
REM Rewrite sums: keep non-installer lines, append fresh installer hash.
set "SUMS_TMP=%SUMS%.tmp"
if exist "%SUMS_TMP%" del "%SUMS_TMP%"
if exist "%SUMS%" (
  for /f "usebackq delims=" %%L in ("%SUMS%") do (
    echo %%L| findstr /I /C:"DynamicIslandLux-Setup-" /C:" %INSTALLER%" >nul
    if errorlevel 1 >>"%SUMS_TMP%" echo %%L
  )
) else if exist "dist\v%VER%\%PORTABLE%" (
  call "%~dp0_sha256.cmd" "dist\v%VER%\%PORTABLE%"
  if errorlevel 1 (
    echo FAILED: SHA256 of portable exe
    exit /b 1
  )
  >>"%SUMS_TMP%" echo %SHA256_HEX%  %PORTABLE%
)
>>"%SUMS_TMP%" echo %SETUP_LINE%
move /Y "%SUMS_TMP%" "%SUMS%" >nul
if errorlevel 1 (
  echo FAILED: could not write SHA256SUMS.txt for installer
  exit /b 1
)
echo %SETUP_LINE%
findstr /I /C:" %INSTALLER%" "%SUMS%" >nul
if errorlevel 1 (
  echo FAILED: installer line missing from SHA256SUMS.txt
  exit /b 1
)

echo.
echo OK - installer: %OUT%
exit /b 0
