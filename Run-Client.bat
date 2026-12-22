@echo off
setlocal
cd /d "%~dp0runtime\Client" || exit /b 1
start "" ClientGL.exe
