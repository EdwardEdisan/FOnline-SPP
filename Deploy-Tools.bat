@echo off
setlocal
cd /d "%~dp0" || exit /b 1

set "out=runtime\x64\Tools"
if not exist "runtime\x64\Server\scripts\critical_table.fos" (
    echo Run Deploy-x64.bat first.
    exit /b 1
)
cmake -DDEPLOY=ON -P cmake/ToolFolders.cmake || exit /b 1
rem Preserve local settings, scripts and editor data on subsequent deployments.
call :assets MacGyver MacGyver.cfg || exit /b 1
call :assets CodeGenerator combat_perks.txt || exit /b 1
call :assets CritableEditor *.ini *.html || exit /b 1
call :assets ObjectEditor ObjectEditor.cfg Custom.cfg Flags.cfg Template.lang || exit /b 1
call :assets WorldEditor WorldEditor.cfg trains.fowm || exit /b 1
for %%d in (ObjectEditor\scripts WorldEditor\scripts WorldEditor\graphics WorldEditor\data) do (
    call :assets %%d /E || exit /b 1
)
echo Ready in %out%.
exit /b 0

:assets
robocopy "Tools\Resources\%1" "%out%\%1" %2 %3 %4 %5 /XC /XN /XO /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
if errorlevel 8 exit /b 1
exit /b 0
