@echo off
setlocal
cd /d "%~dp0.." || exit /b 1
set "csc=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
set "out=build\tools-x64\bin"
if not exist "%out%" mkdir "%out%" || exit /b 1
set "dialog=tools-src\DialogGraph.cs tools-src\DialogView.cs"
"%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\DialogEditor.exe" tools-src\Editor.cs tools-src\Utilities.cs %dialog% || exit /b 1
set "prototypes=tools-src\Prototypes.cs tools-src\PrototypeView.cs"
set "portrait=tools-src\CritterPreview.cs /reference:System.IO.Compression.dll /resource:PReloaded\Tools\FonlineReloaded_Critter_Editor\critter_editor.dat,Portraits.zip /resource:foclassic\Source\F2Palette.h,Palette.h"
"%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\CritterProtoEditor.exe" tools-src\Editor.cs tools-src\Utilities.cs %prototypes% %portrait% || exit /b 1
"%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\CritterTypesCFG_Editor.exe" tools-src\Editor.cs tools-src\Utilities.cs %portrait% || exit /b 1
set "npcs=tools-src\NpcBatch.cs tools-src\NpcView.cs"
"%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\FO2077_map_text_massive_critter_editor.exe" tools-src\Editor.cs tools-src\Utilities.cs %npcs% || exit /b 1
for %%n in (CleaningTool code_generator fonline_color_converter fomap_5v4v_converter) do (
    "%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\%%n.exe" tools-src\Editor.cs tools-src\Utilities.cs || exit /b 1
)
for %%n in (Character-Planner FEV) do (
    "%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\%%n.exe" tools-src\JavaTool.cs || exit /b 1
)
"%csc%" /nologo /platform:x64 /target:exe /main:ToolsTest /out:build\tools-x64\ToolsTest.exe tools-src\Editor.cs tools-src\Utilities.cs %dialog% %prototypes% %npcs% %portrait% tests\ToolsX64.cs || exit /b 1
build\tools-x64\ToolsTest.exe || exit /b 1
exit /b 0
