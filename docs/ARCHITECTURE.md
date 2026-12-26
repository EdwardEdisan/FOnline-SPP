# FOnline SPP architecture

SPP is a standalone Windows x64 game. A local session runs a client and a server in separate processes. The server owns game state. MapperGL is an offline editor. The project makes no compatibility promise to previous SPP versions or its upstream projects.

## 1. Find the implementation

| Responsibility | Start here | Follow through |
| --- | --- | --- |
| Startup and options | [Client](../Source/Client/MainClient.cpp), [Server](../Source/Server/MainServer.cpp), [Mapper](../Source/Mapper/MainMapper.cpp) | [ConfigFile.cpp](../Source/Engine/Core/ConfigFile.cpp), [templates](../Config/) |
| Protocol and shared simulation | [Network](../Source/Engine/Network/), [World](../Source/Engine/World/) | Client message handlers, server decisions and role-specific compile flags |
| Drawing and interaction | [Graphics](../Source/Engine/Graphics/), [Input](../Source/Engine/Input/) | ClientInterface files, Mapper interface and respective script callbacks |
| File lookup, loading and archives | [Shared](../Source/Engine/Shared/), [Resources](../Source/Engine/Resources/) | FileManager path IDs, process working directory and the deployment map |
| Script runtime and native API | [Scripting](../Source/Engine/Scripting/), [ASCompiler](../Source/ASCompiler/) | [SDK](../Source/Extensions/SDK/), [extensions](../Source/Extensions/), [module registration](../Scripts/scripts.cfg) |
| Game rules and assets | [Scripts](../Scripts/), [Content](../Content/) | [Script modules](SCRIPT-MODULES.md), [data consumers](DEPENDENCY-MAP.md) |
| Programs for authors | [Tools](../Tools/), [FOCmd](../Source/Engine/Cmd/) | [Tool integration](TOOLS-INTEGRATION.md) |

See [the full tree](PROJECT-STRUCTURE.md) for every tracked directory and [the native index](native-inventory.csv) for actual compilation and inclusion.

## 2. Source, build and installation

`Source`, `Scripts`, `Config`, `Content` and `Tools` are the editable inputs. The root [CMake project](../CMakeLists.txt) enters [engine configuration](../cmake/Engine/CMakeLists.txt) before building extensions against generated headers. Native Release outputs live under `build/x64/Source`. Managed outputs live under `build/tools-x64`. Each build configuration has its own generated files.

`Game` is a tracked distribution. `runtime/x64` is a local deployment with its own mutable data. A preset build can also stage isolated test directories. Changing a source file affects a running process only after the corresponding build, stage or reload. [Deployment](../cmake/StageGame.ps1) builds each role's directory from inputs. [Publication](../cmake/PublishGame.ps1) requires a new destination.

## 3. Runtime boundaries

ClientGL reads `Engine.cfg` for connection and engine settings. The client scripts read `Client.cfg`, including `[General]` and `[Bindings]`. FOConfig edits both beside the client. `DataFiles.cfg` includes `Resources.cfg`. Mapper reads `Mapper.cfg`, resolves ClientPath and ServerPath relative to the installation, and uses ClientName to select Engine.cfg. Changing a working directory can change asset lookup even when a configuration file exists.

A player action passes through input, interface state, a script or native handler and, when authoritative state is involved, the network. Check the server's acceptance and the state sent back to the client. A local animation alone cannot establish that an action succeeded. A content ID may be referenced by maps, dialogs, prototypes, text tables and scripts simultaneously.

## 4. Version boundaries

Build client, mapper, server, ASCompiler and the eight extension DLLs from compatible inputs. Regenerate the SDK after ABI changes. Verify field sizes, alignment and ownership on both sides. For a protocol change, inspect `NetProtocol.h` and generated `CMake.Net.h`, then test communication with the matching client and server. Shared source may compile differently for each role.

## 5. Persistence

Only the server owns the world and character files. A normal shutdown completes pending writes. Keep `Server/save`, `Server/save-backups` and recovery snapshots outside distribution inputs. Keep each component's logs, caches and settings with that component. See [recovery procedures](../BUILD-x64.md#world-saves-and-recovery).

## 6. Verify a change

1. Trace the source, generator, deployed copy, reader and writer. Check both grouped Game paths and local runtime paths.
2. Build affected roles and run [the test matrix](REGRESSION.md). Use a fresh stage plus an update containing a local edit.
3. Verify the observable result. For an editor, save, reopen and load the result in its game consumer. For persistence, compare a known field after restart.
4. Update affected links, dependency indexes and [the refactoring record](REFACTORING.md). Report any test you could not run.
