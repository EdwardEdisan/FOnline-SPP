@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "config=%~1"
if not defined config set "config=Release"
call Build.bat "%config%" || exit /b 1
call Deploy.bat "%config%" || exit /b 1
