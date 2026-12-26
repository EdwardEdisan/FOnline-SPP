# Editors and utilities

Open [the integration table](TOOLS-INTEGRATION.md) to locate every EXE, source project and dependency. Close the server before editing world data. Keep an untouched copy of the input.

## Choose the right program

| Task | Program | What to check |
| --- | --- | --- |
| Engine, connection and client preferences | FOConfig | Correct installation, preserved unrelated keys, settings after restart |
| Maps and regions | MapperGL, TiledMapper, WorldEditor | PID, coordinates, transitions and load by the server |
| Dialog trees | DialogEditor | Node IDs, reply targets, messages, conditions and result functions |
| NPC instances on maps | NPC batch editor | Selected maps, prototype, direction, team, script references and unaffected scenery |
| Critter types and prototypes | CritterTypesCFG_Editor, CritterProtoEditor | Type ID, alias, inheritance, art, parameters and unchanged unknown fields |
| Item definitions | ObjectEditor | Parent and child values, text lookup and script identifiers |
| Critical hits | CritableEditor | Body region, damage, flags, message and script table |
| Server administration | FOMonitor, FOCmd | Correct test instance and a copied world for offline reading |
| Map and color conversion | MapConverter, ColorConverter, MapperColorTool | Output file, input preservation and a consumer that reads the result |
| Other utilities | CodeGenerator, MacGyver, Character Planner, FEV, CleaningTool | Dependencies, working folder and scope of output |

## Round-trip procedure

1. Run `Build-Tools.bat`. Check each program in a disposable package. Save a file without changing it and compare the bytes to the original.
2. Change one known field, save to a copy, close the editor and reopen. Check the field value and compare unrelated bytes. Inspect line endings, original encoding, comments, repeated keys and numeric IDs.
3. Open the result in its real reader. Use `tests/TestContent.ps1` for dialog, prototype and map exports. Test the critical table separately with `tests/TestCritableEditor.ps1` under Windows PowerShell STA.
4. To validate the GUI launchers, publish into a new directory under build and run `tests/TestToolWindows.ps1 -Stage build/ui-candidate`. The test can write settings or logs. Do not ship that used directory.

## Workflows that need extra checks

### DialogEditor

[DialogGraph.cs](../Tools/DialogEditor/DialogGraph.cs) owns graph relationships and [DialogView.cs](../Tools/DialogEditor/DialogView.cs) renders the editor. Compare reachable replies before and after moving or deleting a node. Preserve demand and result order. Verify the text in the intended language and trigger the dialog in the game.

### NPC batch editing

Filter a small set of maps first. Count affected instances and inspect each proposed change before expanding a batch. Compare an untouched map, a changed map and a map without matching NPCs. Verify movement, faction and encounter behavior in a separate world.

### Portrait previews

Type records identify a visual alias. Prototype records may inherit values. Follow the alias to the archive list and inspect generated or missing frames separately. A broken preview may reflect missing art, an unresolved type or the wrong installation. The previous test corpus resolved 846 of 861 previews. Do not treat unresolved previews as a successful full-art check.

### Java launchers

[Character Planner](https://github.com/Sasabmeg/foclassic-char-planner/tree/72a4d8fd326e52a4c53ea7ec040872f89baed4d5) used target/foclassic-char-planner.jar, SHA-256 `54742E52704EB0992D2B3373982A2C4EC119F39D2A1F00EA5CA10C46055624B7`. [FEV](https://github.com/Sasabmeg/FEV/tree/8e233a213fd1b22101b0ac80d998d02563751841) used target/FEV.jar, original SHA-256 `611EC7B9B45EB3DF1224F9D55E65474046DC6D1F9DFADBE29F377F765C5F5027`. The distributed FEV JAR already has relative paths. Use Tools/FEV/ConfigureFEV.ps1 with -Jar on a copy of the matching original only.

### Historical context

Earlier Win32 comparisons used the [historical editor sources](https://github.com/EdwardEdisan/FOnline-SPP/tree/a4be90b/PReloaded/Tools). An earlier byte-preservation pass covered 1,080 files.

| Data | Inputs | Fields | Example |
| --- | --- | ---: | --- |
| Dialogs | 828 of 828 | 50,368 | all_alco.fodlg, message 100 |
| Critter types | 174 records in one file | 7,482 | CritterTypes.cfg, Alias |
| Prototypes | 32 of 33 list entries | 31,119 | 2238, ST_STRENGTH |
| NPC maps | 219 of 219 | 88,824 | ares_enter.fomap, ST_TEAM_ID |

The [prototype list](../Content/proto/critters/critters.lst) includes 3d. The historical file lived under obsolete/3d. Verify referenced PIDs before changing the list. Other earlier checks included reopening a 12 by 14 TiledMapper map, parsing a sample FOMonitor record and loading WorldEditor data. That result does not establish that every editor action or game branch works today. Use [the current report](REGRESSION.md) for the latest coverage.
