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

### Local session lifecycle

FOnline.exe is a copy of ClientGL at the installation root. It switches to the Client directory and draws the [world menu](../Source/Client/WorldMenu.cpp) before the first network request. Client/ClientGL.exe still supports direct connections. The [Windows Forms fallback](../Tools/SessionManager/Menu.cs) is SessionManager.exe. [LocalSession.cpp](../Source/Client/LocalSession.cpp) creates a GUID directory via a temporary sibling, saves the display name, ID, UTC creation time and schema in world.json, and discovers older named worlds without metadata. Last save comes from the numbered files. The original layout is selectable when present. The launcher never writes simulation data.

Each Play request creates a fresh pair of Windows events. [MainServer.cpp](../Source/Server/MainServer.cpp) opens them and the launcher's process handle. The local path follows the same installation lock, Init, MainLoop and Finish as a manual server. It skips the administration panel and server window. Successful initialization signals readiness. The client receives loopback connection options for this process only. It retains the existing login and registration screens.

Cancellation, client exit and launcher termination request normal server shutdown. The menu waits for its own server to exit before allowing another selection. A failed save is reported through the server exit status. A five-minute startup timeout requests shutdown and leaves the writer time to finish.

### Planned session behavior

The [single-executable plan](SINGLE-EXECUTABLE.md) targets one persistent game window first, then one process for local play. The current launcher and server remain separate processes.

The [session plan](SINGLE-PLAYER.md) defines the target for single player and multiplayer. Cooperative play uses multiplayer rules. The server owns the world timeline and saves all associated characters together. Switching characters or losing the last playable character must preserve the world. Simulation controls must leave connection maintenance responsive.

### Independent worlds — storage boundary

Keep one active world per server process. The optional startup argument `--WorldId A` selects a campaign. A generation identifies a snapshot within that campaign. A future slot will name a retained generation. Session IDs, ports, account names and character IDs never select a save directory. Scope character and item references to the world, since separate campaigns may allocate the same numeric IDs.

~~~text
Worlds/<WorldId>/
  world.json             optional launcher metadata, separate from save generations
  save/                  active world files, clients/, bans/ and publication marker
  save-backups/          current and previous recovery generations
  cache_fail             temporary client index rebuild marker
~~~

[MainServer.cpp](../Source/Server/MainServer.cpp) overrides [FileManager.cpp](../Source/Engine/Shared/FileManager.cpp) entries 38–40 before loading client data. Omitting the option preserves the original paths. [WorldStorage.h](../Source/Server/WorldStorage.h) derives backups from the world path. The server and [Restore-World.ps1](../Tools/WorldRecovery/Restore-World.ps1) share one installation lock because logs and caches still share an installation. Switch worlds by stopping and restarting the server. See [commands](../BUILD-x64.md#select-a-world).

#### Remaining design targets

1. Resolve and lock the chosen world before loading the client index. Keep scripts, maps and engine configuration in their existing component roots. Bind a new session to the selected world and its connection policy. Opening it to guests keeps the same identity.
2. Save a synchronized generation of simulation state, clock, persistent events, quest variables and the complete matching client tree, including inactive characters and ID counters. Wait for the writer to finish. Stage a slot with world ID, generation, format version and file checksums. Publish only after verification. Keep retained slots outside automatic rotation.
3. To restore, stop admission, finish writes and disconnect clients. Check world identity, schema and contents before replacing the active tree under lock. Preserve the previous tree for recovery. Restart with the selected generation alone so a higher file number cannot override the choice. Roll back the entire tree on failure.
4. For legacy import, copy a stopped installation's complete save and backup trees into a fresh world. Validate loading and references before making it selectable. Keep the original untouched. Existing client files contain login data. Keep them private and defer public slot export and account conversion until ownership is defined.
5. Test A → B → A with overlapping local IDs, distinct quest values, pending events and items. Verify isolation after restoring an older A slot and after an interrupted write. Include a world with no playable characters. Changing control or losing the last character must never implicitly load a slot.

See the [session audit](SESSION-AUDIT.md) for evidence and remaining coverage.

## 6. Verify a change

1. Trace the source, generator, deployed copy, reader and writer. Check both grouped Game paths and local runtime paths.
2. Build affected roles and run [the test matrix](REGRESSION.md). Use a fresh stage plus an update containing a local edit.
3. Verify the observable result. For an editor, save, reopen and load the result in its game consumer. For persistence, compare a known field after restart.
4. Update affected links, dependency indexes and [the refactoring record](REFACTORING.md). Report any test you could not run.
