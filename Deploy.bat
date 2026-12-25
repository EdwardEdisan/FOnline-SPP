@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "out=runtime\x64"
set "bin=PReloaded\x64"
set "dll=%bin%"
if "%~1"=="" goto deploy
if /i "%~1"=="prebuilt" goto deploy
set "build="
if /i "%~1"=="Release" set "build=build\x64"
if /i "%~1"=="Debug" set "build=build\x64-debug"
if /i "%~1"=="RelWithDebInfo" set "build=build\x64-relwithdebinfo"
if not defined build (
    echo Usage: Deploy.bat [prebuilt^|Release^|Debug^|RelWithDebInfo]
    exit /b 2
)
set "bin=%build%\foclassic\Source"
set "dll=%build%\PReloaded\Server\extensions"
:deploy
if not exist "PReloaded\Client\FOConfig.exe" goto missing
set "libs=Utils client_utils parameters client_parameters check_look online_stats MapperUtils IntellisenseCreator"
for %%f in (Server.exe ClientGL.exe MapperGL.exe ASCompiler.exe) do if not exist "%bin%\%%f" goto missing
for %%f in (%libs%) do if not exist "%dll%\%%f64.dll" goto missing
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $root=(Join-Path $pwd 'runtime\x64')+'\'; if(Get-Process | Where-Object {$_.Path -and $_.Path.StartsWith($root,[StringComparison]::OrdinalIgnoreCase)}){throw 'Close runtime\x64 applications first.'}; if((Get-Item PReloaded\Client\fallout.dat).Length -lt 1024 -or (Get-Item PReloaded\Client\data\base.zip).Length -lt 1024){throw 'Run git lfs pull first.'}" || exit /b 1
for %%d in (Client Mapper Server) do (
    call :sync PReloaded\%%d %out%\%%d *.cfg *.txt /XC /XN /XO /XF Server.cfg FOnline.cfg || exit /b 1
    call :sync PReloaded\%%d\data %out%\%%d\data /E /XD cache || exit /b 1
)
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $enc=[Text.Encoding]::GetEncoding(28591); foreach($f in 'Server\Server.cfg','Client\FOnline.cfg'){$dest='runtime\x64\'+$f; if(!(Test-Path $dest)){$s=[IO.File]::ReadAllText('PReloaded\'+$f,$enc); $s=$s.Replace('Port=2238','Port=2241').Replace('RemotePort = 2238','RemotePort = 2241'); [IO.File]::WriteAllText($dest,$s,$enc)}}" || exit /b 1
call :sync PReloaded\Client %out%\Client fallout.dat || exit /b 1
call :sync PReloaded\Server\maps %out%\Server\maps /E /XC /XN /XO /XF *.fomapb || exit /b 1
for %%d in (config dialogs proto scripts text) do (
    call :sync PReloaded\Server\%%d %out%\Server\%%d /E /XF *.exe *.dll *.pdb *.fosb *.fosp *.fomapb *.bat *.sh || exit /b 1
)
if not exist "%out%\Client\clientlogs" mkdir "%out%\Client\clientlogs" || exit /b 1
if not exist "%out%\Server\profiler" mkdir "%out%\Server\profiler" || exit /b 1
copy /y "%bin%\Server.exe" "%out%\Server\" >nul || exit /b 1
copy /y "PReloaded\Server\Restore-World.ps1" "%out%\Server\" >nul || exit /b 1
copy /y "PReloaded\Client\FOConfig.exe" "%out%\Client\" >nul || exit /b 1
copy /y "%bin%\ClientGL.exe" "%out%\Client\" >nul || exit /b 1
copy /y "%bin%\MapperGL.exe" "%out%\Mapper\" >nul || exit /b 1
copy /y "%bin%\ASCompiler.exe" "%out%\Server\scripts\" >nul || exit /b 1
for %%f in (%libs%) do copy /y "%dll%\%%f64.dll" "%out%\Server\scripts\" >nul || exit /b 1
echo Ready in %out%. Use Run-Server.bat, Run-Client.bat or Run-Mapper.bat.
exit /b 0
:sync
robocopy %* /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
if errorlevel 8 exit /b 1
exit /b 0
:missing
echo Missing x64 files in %bin% or %dll%.
exit /b 1
