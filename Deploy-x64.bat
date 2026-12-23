@echo off
call "%~dp0Deploy.bat" %*
exit /b %errorlevel%
