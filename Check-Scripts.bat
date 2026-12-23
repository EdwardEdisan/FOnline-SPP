@echo off
setlocal
cd /d "%~dp0runtime\x64\Server\scripts" || exit /b 1
rem IntellisenseCreator writes relative to the compiler working directory.
if not exist scripts\_solution mkdir scripts\_solution || exit /b 1
for %%r in (Server Client Mapper) do call :check %%r || exit /b 1
echo Script checks complete.
exit /b 0

:check
echo Checking %1 scripts...
ASCompiler.exe --ScriptsCfg --%1 > "..\check-%1.log" 2>&1
if not "%errorlevel%"=="0" (
    type "..\check-%1.log"
    exit /b 1
)
exit /b 0
