@echo off
setlocal EnableExtensions
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0_build-release.ps1"
exit /b %ERRORLEVEL%
