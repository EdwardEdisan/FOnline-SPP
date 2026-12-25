@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "out=build\tools-x64\bin"
if not exist "%out%" mkdir "%out%" || exit /b 1
set "source=Tools\FOConfig\FOConfig.cs"
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /platform:x64 /optimize+ /win32icon:foclassic\Legacy\FOConfig\app.ico /out:"%out%\FOConfig.exe" "%source%" Tools\Shared\GamePaths.cs || exit /b 1
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:exe /platform:x64 /main:ConfigTest /out:build\tools-x64\FOConfigTest.exe "%source%" Tools\Shared\GamePaths.cs tests\FOConfigTest.cs || exit /b 1
build\tools-x64\FOConfigTest.exe || exit /b 1
echo Built %out%\FOConfig.exe
