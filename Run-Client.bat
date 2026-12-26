@echo off
setlocal
set "dir=%~dp0runtime\x64\Client"
if /i "%~1"=="x64" (
    set "dir=%~dp0build\x64\client-test"
) else if not "%~1"=="" exit /b 2
if not exist "%dir%\ClientGL.exe" (
    echo Missing ClientGL.exe. Run Deploy.bat or build the test component first.
    exit /b 1
)
cd /d "%dir%" || exit /b 1
start "" ClientGL.exe
exit /b %errorlevel%
