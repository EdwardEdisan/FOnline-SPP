@echo off
setlocal
call "%~dp0_compile_server.bat" || exit /b 1
if "%~1"=="" exit /b 0
pushd "%~dp0..\..\..\build\x64\script-check\scripts" || exit /b 1
ASCompiler.exe --Server "%~1"
set "result=%errorlevel%"
popd
exit /b %result%
