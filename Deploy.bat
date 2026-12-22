@echo off
setlocal
cd /d "%~dp0"
set "out=build\x86"
if "%~1"=="" goto deploy
if /i "%~1"=="Release" goto deploy
if /i "%~1"=="Debug" (
    set "out=build\x86-debug"
    goto deploy
)
if /i "%~1"=="RelWithDebInfo" (
    set "out=build\x86-relwithdebinfo"
    goto deploy
)
echo Usage: Deploy.bat [Release^|Debug^|RelWithDebInfo]
exit /b 2
:deploy
set "exe=%out%\foclassic\Source"
set "dll=%out%\PReloaded\Server\extensions"
set "apps=Server ClientGL ClientDX MapperGL MapperDX ASCompiler"
set "libs=Utils client_utils parameters client_parameters check_look online_stats MapperUtils IntellisenseCreator"
for %%i in (%apps%) do if not exist "%exe%\%%i.exe" goto missing
for %%i in (%libs%) do if not exist "%dll%\%%i.dll" goto missing
powershell.exe -NoProfile -Command "$root=(Join-Path $pwd 'runtime')+'\'; if(Get-Process | Where-Object {$_.Path -and $_.Path.StartsWith($root,[StringComparison]::OrdinalIgnoreCase)}){throw 'Close runtime applications before deploying.'}" || exit /b 1
for %%d in (Client Mapper Server) do (
    call :sync PReloaded\%%d runtime\%%d *.cfg *.txt /XC /XN /XO || exit /b 1
    call :sync PReloaded\%%d\data runtime\%%d\data /E /XD cache || exit /b 1
)
for %%d in (config dialogs maps proto scripts text) do (
    call :sync PReloaded\Server\%%d runtime\Server\%%d /E /XF *.exe *.dll *.pdb *.fosb *.fosp *.fomapb *.bat *.sh || exit /b 1
)
if not exist runtime\Server\profiler mkdir runtime\Server\profiler
if exist PReloaded\Client\fallout.dat (
    call :sync PReloaded\Client runtime\Client fallout.dat || exit /b 1
)
if not exist runtime\Client\fallout.dat echo WARNING: Missing runtime\Client\fallout.dat
for %%a in (%apps%) do (
    call :install %%a || exit /b 1
)
for %%i in (%libs%) do (
    copy /y "%dll%\%%i.dll" runtime\Server\scripts\ >nul || exit /b 1
    if exist "%dll%\%%i.pdb" (
        copy /y "%dll%\%%i.pdb" runtime\Server\scripts\ >nul || exit /b 1
    )
)
echo Deployed %out% to runtime
exit /b 0
:install
set "dest=Server"
if "%1"=="ASCompiler" set "dest=Server\scripts"
for %%i in (ClientGL ClientDX) do if "%1"=="%%i" set "dest=Client"
for %%i in (MapperGL MapperDX) do if "%1"=="%%i" set "dest=Mapper"
copy /y "%exe%\%1.exe" runtime\%dest%\ >nul || exit /b 1
copy /y "%exe%\%1.pdb" runtime\%dest%\ >nul || exit /b 1
exit /b 0
:sync
robocopy %* /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
if errorlevel 8 exit /b 1
exit /b 0
:missing
echo Missing binaries. Run Build-x86.bat %1 first.
exit /b 1
