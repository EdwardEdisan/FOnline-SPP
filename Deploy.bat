@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "manager=Game\SessionManager.exe"
set "launcher=Game\FOnline.exe"
set "out=runtime\x64"
set "client=Game\Client"
set "mapper=Game\Mapper"
set "server=Game\Server"
set "compiler=Game\Server\scripts"
set "dll=%compiler%"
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
set "bin=%build%\Source\Engine"
set "manager=%bin%\SessionManager.exe"
if not exist "%manager%" goto missing
set "launcher=%bin%\FOnline.exe"
if not exist "%launcher%" goto missing
set "client=%bin%"
set "mapper=%bin%"
set "server=%bin%"
set "compiler=%bin%"
set "dll=%build%\Source\Extensions"
:deploy
if not exist "%launcher%" if exist "%out%\FOnline.exe" (
    echo Cannot mix a previous local launcher with this prebuilt package. Use Deploy.bat Release.
    exit /b 1
)
if not exist "Game\Client\FOConfig.exe" goto missing
for %%f in ("%server%\Server.exe" "%client%\ClientGL.exe" "%mapper%\MapperGL.exe" "%compiler%\ASCompiler.exe") do if not exist "%%~f" goto missing
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $root=(Join-Path $pwd 'runtime\x64')+'\'; if(Get-Process | Where-Object {$_.Path -and $_.Path.StartsWith($root,[StringComparison]::OrdinalIgnoreCase)}){throw 'Close runtime\x64 applications first.'}; if((Get-Item Content\fallout.dat).Length -lt 1024 -or (Get-Item Content\assets\base.zip).Length -lt 1024){throw 'Run git lfs pull first.'}" || exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "cmake\StageGame.ps1" -Profile Runtime -Dest "%out%" -LibDir "%dll%" -Port 2241 || exit /b 1
copy /y "%server%\Server.exe" "%out%\Server\" >nul || exit /b 1
copy /y "Game\Client\FOConfig.exe" "%out%\Client\" >nul || exit /b 1
copy /y "%client%\ClientGL.exe" "%out%\Client\" >nul || exit /b 1
copy /y "%mapper%\MapperGL.exe" "%out%\Mapper\" >nul || exit /b 1
copy /y "%compiler%\ASCompiler.exe" "%out%\Server\scripts\" >nul || exit /b 1
if exist "%manager%" copy /y "%manager%" "%out%\" >nul || exit /b 1
if exist "%launcher%" (
    copy /y "%launcher%" "%out%\" >nul || exit /b 1
    echo Local worlds: %out%\FOnline.exe
)
echo Ready in %out%. Use Run-Server.bat, Run-Client.bat or Run-Mapper.bat.
exit /b 0
:missing
echo Missing x64 executable. Check Game or the selected build.
exit /b 1
