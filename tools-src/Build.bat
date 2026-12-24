@echo off
setlocal
cd /d "%~dp0.." || exit /b 1
set "csc=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
set "out=build\tools-x64\bin"
if not exist "%out%" mkdir "%out%" || exit /b 1
for %%n in (DialogEditor CritterTypesCFG_Editor CritterProtoEditor FO2077_map_text_massive_critter_editor CleaningTool code_generator fonline_color_converter fomap_5v4v_converter) do (
    "%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\%%n.exe" tools-src\Editor.cs tools-src\Utilities.cs || exit /b 1
)
for %%n in (Character-Planner FEV) do (
    "%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\%%n.exe" tools-src\JavaTool.cs || exit /b 1
)
"%csc%" /nologo /platform:x64 /target:exe /main:ToolsTest /out:build\tools-x64\ToolsTest.exe tools-src\Editor.cs tools-src\Utilities.cs tests\ToolsX64.cs || exit /b 1
build\tools-x64\ToolsTest.exe || exit /b 1
exit /b 0
