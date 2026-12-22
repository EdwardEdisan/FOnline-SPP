@echo off
setlocal
cd /d "%~dp0runtime\Server" || exit /b 1
start "" Server.exe --Start
