@echo off
setlocal
if /i "%~1"=="x64" (
    cd /d "%~dp0build\x64\server-test" || exit /b 1
    start "" Server.exe --Start --FileLog
    exit /b
)
if not "%~1"=="" exit /b 2
call "%~dp0Run-x64.bat" Server
exit /b %errorlevel%
