@echo off
setlocal
call "%~dp0Build.bat" "%~1" check || exit /b 1
