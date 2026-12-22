@echo off
setlocal
cd /d "%~dp0"
call Build-x86.bat %1 || exit /b 1
call Deploy.bat %1 || exit /b 1
