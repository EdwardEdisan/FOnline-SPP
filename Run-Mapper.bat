@echo off
setlocal
cd /d "%~dp0runtime\Mapper" || exit /b 1
start "" MapperGL.exe
