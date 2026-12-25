@echo off
call "%~dp0..\..\..\Check-x64.bat" Release
exit /b %errorlevel%
