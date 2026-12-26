# Tool source and package map

[ToolFolders.cmake](../cmake/ToolFolders.cmake) defines the names below. A distributed folder is relative to Game. The local folder is relative to runtime/x64/Tools. FOConfig also runs directly in Client. Source entries are relative to Tools unless marked Source.

| Program | Distribution folder | Local folder | Source | Required files beside EXE |
| --- | --- | --- | --- | --- |
| CritableEditor.exe | Tools/Editors/CritableEditor | CritableEditor | CritableEditor | CritableEditor.exe.config |
| FOMonitor.exe | Tools/Administration/FOMonitor | FOMonitor | FOMonitor | FOMonitor.exe.config, ObjectListView.dll |
| ObjectEditor.exe | Tools/Editors/ObjectEditor | ObjectEditor | ObjectEditor | ObjectEditor.exe.config, FOCommon.dll, DatLib.dll, ScriptHost.dll, CSScriptLibrary.dll, ObjectListView.dll, Ionic.Zip.dll, zlib.net.dll |
| TiledMapper.exe | Tools/Editors/TiledMapper | TiledMapper | TiledMapper | TiledMapper.exe.config, FOCommon.dll |
| WorldEditor.exe | Tools/Editors/WorldEditor | WorldEditor | WorldEditor | WorldEditor.exe.config, FOCommon.dll, ScriptHost.dll, CSScriptLibrary.dll, ObjectListView.dll |
| FOConfig.exe | Client | FOConfig | FOConfig | See resources |
| DialogEditor.exe | Tools/Editors/DialogEditor | DialogEditor | DialogEditor | See resources |
| CritterTypesCFG_Editor.exe | Tools/Editors/CritterTypesEditor | CritterTypesCFG_Editor | Shared/Editor.cs and Shared/CritterPreview.cs | See resources |
| CritterProtoEditor.exe | Tools/Editors/CritterProtoEditor | FonlineReloaded_Critter_Editor | CritterProtoEditor and Shared/CritterPreview.cs | See resources |
| FO2077_map_text_massive_critter_editor.exe | Tools/Editors/NPCBatchEditor | fo2077_Map_Text_Massive_Critter_Editor | NPCEditor | See resources |
| code_generator.exe | Tools/Utilities/CodeGenerator | CodeGenerator | Shared/Utilities.cs | See resources |
| fomap_5v4v_converter.exe | Tools/Converters/MapConverter | FOMAP_5v4v_Converter | Shared/Utilities.cs | See resources |
| fonline_color_converter.exe | Tools/Converters/ColorConverter | Fonline_Color_Converter | Shared/Utilities.cs | See resources |
| MapperColorTool.exe | Tools/Converters/MapperColorTool | MapperColorTool | ThirdParty/MapperColorTool | See resources |
| MacGyver.exe | Tools/Utilities/MacGyver | MacGyver | ThirdParty/MacGyver | ObjectListView.dll |
| Character-Planner.exe | Tools/Utilities/CharacterPlanner | Character-Planner | Shared/JavaTool.cs and ThirdParty/Character-Planner | foclassic-char-planner.jar |
| FEV.exe | Tools/Utilities/FEV | FEV | Shared/JavaTool.cs and ThirdParty/FEV | FEV.jar |
| CleaningTool.exe | Tools/Utilities/CleaningTool | CleaningTool | Shared/Utilities.cs | See resources |
| FOCmd.exe | Tools/Administration/FOCmd | Separate native build | Source/Engine/Cmd | Native CLI |

## Build and publish

[Build-Tools.bat](../Build-Tools.bat) copies MSBuild projects to build/tools-x64/projects, targets .NET Framework 4.8 and invokes Build-Config and [Tools/Build.bat](../Tools/Build.bat). The latter compiles shared C# sources into several programs. The EXE name selects the mode in some editors. Changing one source may affect multiple programs.

- Run `cmake -P cmake/ToolFolders.cmake` to validate the existing distribution, including AMD64 headers and required sidecars.
- Run `Deploy-Tools.bat` after Deploy.bat for a flat local tool installation. Preserve local editor configuration and working data across updates.
- Use `cmake -DPUBLISH=ON -P cmake/ToolFolders.cmake` only to update the tracked editor binaries and FOConfig. Use [PublishGame.ps1](../cmake/PublishGame.ps1) to produce a complete new candidate with resources.
- Keep MacGyver beside its own ObjectListView.dll. The other consumers use the shared version under Tools/ThirdParty. Preserve Ionic.Zip, zlib.net, CSScriptLibrary and license files. FEV and Character Planner require a working Java runtime and the matching JAR.

## File lookup

[GamePaths.cs](../Tools/Shared/GamePaths.cs) calculates the installation root from the program folder. Check both Tools/category/program and Tools/program, including a launch from an unrelated working directory. FOConfig uses local Engine.cfg when present. Other editors may read paths from their own templates in Tools/Resources.

- CritableEditor opens Server/scripts/critical_table.fos. Preserve the original encoding and unrelated comments. Test the x64 UI on an isolated installation.
- ObjectEditor needs prototype data, text, definitions and scripts. Check relative paths from the actual process and configuration locations.
- WorldEditor consumes text, dialogs, prototypes, maps and world map data. Its shipped scripts come from Tools/Resources/WorldEditor. Inspect the selected paths before writing.
- The prototype and type editors use portrait resources embedded from Tools/CritterProtoEditor/Resources/critter_editor.dat and the engine palette. Their external art roots depend on the selected document.
- FOCommon, DATLib and ScriptHost are library projects. FOCmd is a native program with its own test. It is outside the 18-window smoke suite.

See [editor procedures](TOOLS.md) for format-level verification.
