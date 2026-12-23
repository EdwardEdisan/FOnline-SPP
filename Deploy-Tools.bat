@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "bin=PReloaded\Tools\x64"
set "out=runtime\x64\Tools"
if not exist "runtime\x64\Server\scripts\critical_table.fos" (
    echo Run Deploy-x64.bat first.
    exit /b 1
)
for %%p in (CritableEditor FOMonitor ObjectEditor TiledMapper WorldEditor) do (
    if not exist "%out%\%%p" mkdir "%out%\%%p" || exit /b 1
    for %%f in (%%p.exe %%p.exe.config) do copy /y "%bin%\%%f" "%out%\%%p\" >nul || exit /b 1
)
call :libs FOMonitor ObjectListView || exit /b 1
call :libs ObjectEditor FOCommon DatLib ScriptHost CSScriptLibrary ObjectListView Ionic.Zip zlib.net || exit /b 1
call :libs TiledMapper FOCommon || exit /b 1
call :libs WorldEditor FOCommon ScriptHost CSScriptLibrary ObjectListView || exit /b 1
rem Preserve local settings, scripts and editor data on subsequent deployments.
call :assets CritableEditor *.ini *.html || exit /b 1
call :assets ObjectEditor ObjectEditor.cfg Custom.cfg Flags.cfg Template.lang || exit /b 1
call :assets WorldEditor WorldEditor.cfg trains.fowm || exit /b 1
for %%d in (ObjectEditor\scripts WorldEditor\scripts WorldEditor\graphics WorldEditor\data) do (
    call :assets %%d /E || exit /b 1
)
echo Ready in %out%.
exit /b 0

:libs
set "dest=%out%\%1"
shift
:next
if "%1"=="" exit /b 0
copy /y "%bin%\%1.dll" "%dest%\" >nul || exit /b 1
shift
goto next

:assets
robocopy "PReloaded\Tools\%1" "%out%\%1" %2 %3 %4 %5 /XC /XN /XO /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
if errorlevel 8 exit /b 1
exit /b 0
