@echo off
setlocal
cd /d "%~dp0.." || exit /b 1
set "csc=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
set "out=build\tools-x64\bin"
if not exist "%out%" mkdir "%out%" || exit /b 1
set "shared=Tools\Shared"
set "common=%shared%\Editor.cs %shared%\Utilities.cs %shared%\GamePaths.cs"
set "dialog=Tools\DialogEditor\DialogGraph.cs Tools\DialogEditor\DialogView.cs"
"%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\DialogEditor.exe" %common% %dialog% || exit /b 1
set "prototypes=Tools\CritterProtoEditor\Prototypes.cs Tools\CritterProtoEditor\PrototypeView.cs"
set "portrait=%shared%\CritterPreview.cs /reference:System.IO.Compression.dll /resource:PReloaded\Tools\FonlineReloaded_Critter_Editor\critter_editor.dat,Portraits.zip /resource:Source\Engine\Graphics\F2Palette.h,Palette.h"
"%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\CritterProtoEditor.exe" %common% %prototypes% %portrait% || exit /b 1
"%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\CritterTypesCFG_Editor.exe" %common% %portrait% || exit /b 1
set "npcs=Tools\NPCEditor\NpcBatch.cs Tools\NPCEditor\NpcView.cs"
"%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\FO2077_map_text_massive_critter_editor.exe" %common% %npcs% || exit /b 1
for %%n in (CleaningTool code_generator fonline_color_converter fomap_5v4v_converter) do (
    "%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\%%n.exe" %common% || exit /b 1
)
for %%n in (Character-Planner FEV) do (
    "%csc%" /nologo /platform:x64 /optimize+ /target:winexe /out:"%out%\%%n.exe" %shared%\JavaTool.cs || exit /b 1
)
"%csc%" /nologo /platform:x64 /target:exe /main:ToolsTest /out:build\tools-x64\ToolsTest.exe %common% %dialog% %prototypes% %npcs% %portrait% tests\ToolsX64.cs || exit /b 1
build\tools-x64\ToolsTest.exe || exit /b 1
exit /b 0
