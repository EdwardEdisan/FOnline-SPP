@echo off
setlocal
if /i "%~1"=="x64" (
    cd /d "%~dp0build\x64\mapper-test\Mapper" || exit /b 1
    start "" MapperGL.exe
    exit /b
)
cd /d "%~dp0runtime\Mapper" || exit /b 1
start "" MapperGL.exe
