@echo off
setlocal
set "dir=%~dp0runtime\x64\Mapper"
if /i "%~1"=="x64" (
    set "dir=%~dp0build\x64\mapper-test\Mapper"
) else if not "%~1"=="" exit /b 2
if not exist "%dir%\MapperGL.exe" (
    echo Missing MapperGL.exe. Run Deploy.bat or build the test component first.
    exit /b 1
)
cd /d "%dir%" || exit /b 1
start "" MapperGL.exe
exit /b %errorlevel%
