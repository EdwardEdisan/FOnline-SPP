# Source to installation map

[StageGame.ps1](../cmake/StageGame.ps1) selects the profile. [DeployServerData.ps1](../cmake/DeployServerData.ps1) handles server data and conflict detection. [PublishGame.ps1](../cmake/PublishGame.ps1) assembles the grouped distribution.

| Source | Installation path | Readers and behavior |
| --- | --- | --- |
| Config/Client/Engine.cfg | Client/Engine.cfg | ClientGL and Mapper engine options, host, port and display |
| Config/Client/Client.cfg | Client/Client.cfg | Client scripts, FOConfig, preferences and bindings |
| Config/Client/DataFiles.cfg and Resources.cfg | Client/ | Ordered archive list and include |
| Config/Client/*.txt | Client/ | Map buttons and name styling |
| Config/Mapper | Mapper/ | Mapper.cfg, tabs and instructions |
| Config/Server/Server.cfg | Server/Server.cfg | Server settings, listening port and persistence |
| Content/assets | Client/data | Client, mapper and portrait readers |
| Content/fallout.dat | Client/fallout.dat | Archive at the client root, tracked by LFS |
| Content/mapper | Mapper/data | Panel images, plug-in defaults and interface data |
| Content/config | Server/config | Access rules, trains, weather, statistics and caravans |
| Content/data | Server/data | Type editor, engine and scripts |
| Content/dialogs | Server/dialogs | DialogEditor, WorldEditor and server |
| Content/maps | Server/maps | Mapper, TiledMapper, WorldEditor, NPC editor and server |
| Content/proto | Server/proto | CritterProtoEditor, ObjectEditor, WorldEditor and server |
| Content/text | Server/text | Message consumers, critical table and item editors |
| Scripts/{Server,Client,Mapper,Shared} | Server/scripts | Role prefix removed. Gameplay groups flatten to filenames. Client subdirectories remain |
| Scripts/scripts.cfg | Server/scripts/scripts.cfg | Role loading and bindings |
| Tools/WorldRecovery/Restore-World.ps1 | Server/Restore-World.ps1 | Recovery relative to the installed script |
| Tools/Resources and Tools/ThirdParty | Component-specific directories | [Tool mapping](TOOLS-INTEGRATION.md) |

## How to follow a path

Start at the actual EXE working directory. Check [FileManager.cpp](../Source/Engine/Shared/FileManager.cpp), direct filesystem accesses and [GamePaths.cs](../Tools/Shared/GamePaths.cs). A relative path can mean a different file after Mapper switches roots. Prototype previews opened from Content use Content/data/CritterTypes.cfg and Content/assets. A deployed document resolves against sibling Server and Client directories.

## Profile boundaries

- Runtime stages Server, Client and Mapper. The server and client test profiles can each stage a single component. Mapper stages all three data roots and omits the recovery helper.
- StageGame substitutes ports for new Server.cfg and Engine.cfg outside the mapper profile. It preserves existing settings, with a hash allowlist for historical unchanged archive lists and mapper defaults.
- Server deployment compares source, destination and recorded baseline. Review conflicts in the reported relative paths and keep the manifest with its deployment. Client assets are copied independently.
- Prebuilt gets binaries from Game. Release gets them from build/x64/Source/Engine and build/x64/Source/Extensions. Both use Game/Client/FOConfig.exe.
- Installation edits never flow back automatically. Review changes in an isolated installation, then apply them to the owning source. Keep caches, logs, checkpoints and saves local.
