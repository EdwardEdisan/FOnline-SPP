@echo off
setlocal
set "dir=%~dp0runtime\x64\Server"
if /i "%~1"=="x64" (
    set "dir=%~dp0build\x64\server-test"
) else if not "%~1"=="" exit /b 2
if not exist "%dir%\Server.exe" (
    echo Missing Server.exe. Run Deploy.bat or build the test component first.
    exit /b 1
)
cd /d "%dir%" || exit /b 1
start "" Server.exe --Start --FileLog
exit /b %errorlevel%
