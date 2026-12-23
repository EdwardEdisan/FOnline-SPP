@echo off
setlocal
if /i "%~1"=="x64" (
    cd /d "%~dp0build\x64\client-test" || exit /b 1
    start "" ClientGL.exe
    exit /b
)
cd /d "%~dp0runtime\Client" || exit /b 1
start "" ClientGL.exe
