@echo off
setlocal
if /i "%~1"=="x64" (
    cd /d "%~dp0build\x64\server-test" || exit /b 1
    start "" Server.exe --Start --FileLog
    exit /b
)
cd /d "%~dp0runtime\Server" || exit /b 1
start "" Server.exe --Start
