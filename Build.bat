@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 1
for /f "usebackq delims=" %%V in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT exit /b 1
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
set "config=windows-x64"
set "preset=release-x64"
if "%~1"=="" goto build
if /i "%~1"=="Release" goto build
if /i "%~1"=="Debug" (
    set "config=debug-x64"
    set "preset=debug-x64"
    goto build
)
if /i "%~1"=="RelWithDebInfo" (
    set "config=relwithdebinfo-x64"
    set "preset=relwithdebinfo-x64"
    goto build
)
if /i "%~1"=="ASan" (
    set "config=asan-x64"
    set "preset=asan-x64"
    goto build
)
echo Usage: Build.bat [Release^|Debug^|RelWithDebInfo^|ASan] [client^|server^|mapper^|check]
exit /b 2
:build
if not "%~2"=="" (
    if /i not "%~2"=="client" if /i not "%~2"=="server" if /i not "%~2"=="mapper" if /i not "%~2"=="check" exit /b 2
)
cmake --preset %config% || exit /b 1
if /i "%~2"=="mapper" (
    cmake --build --preset %preset% --target stage-x64-mapper || exit /b 1
    exit /b 0
)
if /i "%~2"=="client" (
    cmake --build --preset %preset% --target stage-x64-client || exit /b 1
    exit /b 0
)
if /i "%~2"=="server" (
    cmake --build --preset %preset% --target stage-x64-server || exit /b 1
    exit /b 0
)
if /i "%~2"=="check" (
    cmake --build --preset %preset% --target check-x64-tools || exit /b 1
) else (
    cmake --build --preset %preset% || exit /b 1
)
