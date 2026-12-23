@echo off
setlocal
call "%~dp0Build-x64.bat" "%~1" check || exit /b 1
