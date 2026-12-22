@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 1
for /f "usebackq delims=" %%V in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT exit /b 1
call "%VSROOT%\VC\Auxiliary\Build\vcvars32.bat" || exit /b 1
set "config=windows-x86"
set "preset=release-x86"
if "%~1"=="" goto build
if /i "%~1"=="Release" goto build
if /i "%~1"=="Debug" (
    set "config=debug-x86"
    set "preset=debug-x86"
    goto build
)
if /i "%~1"=="RelWithDebInfo" (
    set "config=relwithdebinfo-x86"
    set "preset=relwithdebinfo-x86"
    goto build
)
echo Usage: Build-x86.bat [Release^|Debug^|RelWithDebInfo]
exit /b 2
:build
cmake --preset %config% || exit /b 1
cmake --build --preset %preset% || exit /b 1
