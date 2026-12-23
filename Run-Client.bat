@echo off
setlocal
if /i "%~1"=="x64" (
    cd /d "%~dp0build\x64\client-test" || exit /b 1
    start "" ClientGL.exe
    exit /b
)
if not "%~1"=="" exit /b 2
call "%~dp0Run-x64.bat" Client
exit /b %errorlevel%
