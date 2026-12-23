@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if /i "%~1"=="Server" goto server
if /i "%~1"=="Client" goto client
if /i "%~1"=="Mapper" goto mapper
echo Usage: Run-x64.bat Server^|Client^|Mapper
exit /b 2
:server
if not exist runtime\x64\Server\Server.exe goto missing
cd runtime\x64\Server || exit /b 1
start "" Server.exe --Start --FileLog
exit /b
:client
if not exist runtime\x64\Client\ClientGL.exe goto missing
cd runtime\x64\Client || exit /b 1
start "" ClientGL.exe
exit /b
:mapper
if not exist runtime\x64\Mapper\MapperGL.exe goto missing
cd runtime\x64\Mapper || exit /b 1
start "" MapperGL.exe
exit /b
:missing
echo Run Deploy-x64.bat first.
exit /b 1
