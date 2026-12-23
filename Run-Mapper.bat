@echo off
setlocal
if /i "%~1"=="x64" (
    cd /d "%~dp0build\x64\mapper-test\Mapper" || exit /b 1
    start "" MapperGL.exe
    exit /b
)
if not "%~1"=="" exit /b 2
call "%~dp0Run-x64.bat" Mapper
exit /b %errorlevel%
