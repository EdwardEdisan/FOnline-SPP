# Repository and installation directory guide

Start with the [architecture](ARCHITECTURE.md) for runtime behavior or the [deployment map](DEPENDENCY-MAP.md) for individual files. This inventory lists every tracked directory. Indentation denotes ownership. Counts include descendants and exclude generated local directories.

## Root files

| Entry | Purpose |
| --- | --- |
| README.md, AGENTS.md | Player entry points and contributor workflows |
| BUILD-x64.md, BUILD-x86.md | Supported build and archived Win32 notes |
| ROADMAP.md | Historical modernization plan |
| LICENSE, FOClassic_README.md, PReloaded_README.md | License and upstream history |
| .gitattributes, .gitignore | LFS, byte preservation, local and generated exclusions |
| CMakeLists.txt, CMakePresets.json | Build entry point and configuration selection |
| Build.bat, Build-Deploy.bat | Compile a native configuration or compile and deploy it |
| Build-Config.bat, Build-Tools.bat | FOConfig and managed editor builds |
| Check-x64.bat, Check-Scripts.bat | Native and script tests from source or deployed scripts |
| Deploy.bat, Deploy-Tools.bat | Local game and tool installations |
| Run-Client.bat, Run-Mapper.bat, Run-Server.bat | Start a component from runtime or its isolated x64 stage |

## Generated directories

- `build/x64/Source/Engine` holds ClientGL, Server, MapperGL, ASCompiler and the Cmd directory with FOCmd. `Source/Extensions` beside Engine contains DLLs.
- `build/x64/cmake/Engine` holds generated CMake headers and the engine SDK output. `build/x64/_deps` holds extracted inputs.
- `build/x64/{client-test,mapper-test,server-test}` are independent stages. The mapper stage has three sibling component directories. Debug, RelWithDebInfo and ASan have separate build roots.
- `build/tools-x64` contains copied projects, managed test programs and the bin folder.
- `runtime/x64` contains Client, Mapper, Server, optionally Tools, and the server data manifest. Keep the manifest with that installation.

## Tracked directories

### .agents

Local skills and UI metadata. Start at [AGENTS.md](../AGENTS.md).

~~~text
.agents/ (42)
  skills/ (42)
    angelscript-development/ (2)
      agents/ (1)
    build-deploy/ (2)
      agents/ (1)
    client-interface/ (2)
      agents/ (1)
    configuration/ (2)
      agents/ (1)
    dependency-maintenance/ (2)
      agents/ (1)
    documentation/ (2)
      agents/ (1)
    engine-development/ (2)
      agents/ (1)
    game-content/ (2)
      agents/ (1)
    graphics-media/ (2)
      agents/ (1)
    mapper-development/ (2)
      agents/ (1)
    native-extensions/ (2)
      agents/ (1)
    project-audit/ (2)
      agents/ (1)
    project-refactoring/ (2)
      agents/ (1)
    release-packaging/ (2)
      agents/ (1)
    repository-maintenance/ (2)
      agents/ (1)
    script-indexes/ (2)
      agents/ (1)
    server-development/ (2)
      agents/ (1)
    session-management/ (2)
      agents/ (1)
    testing/ (2)
      agents/ (1)
    tools-development/ (2)
      agents/ (1)
    world-recovery/ (2)
      agents/ (1)
~~~

### Config

Templates copied on first deployment. Preserve user changes on updates.

~~~text
Config/ (10)
  Client/ (6)
  Mapper/ (3)
  Server/ (1)
~~~

### Content

Authoritative game assets, data tables and references. Keep file IDs stable.

~~~text
Content/ (1782)
  assets/ (290)  Client archives copied to Client/data
    art/ (224)
      intrface/ (154)
        cards/ (43)
          enclave/ (1)
          misc/ (1)
          neutral/ (21)
          stealth/ (10)
          unarmed/ (10)
        maps/ (1)
        psycho/ (5)
      inven/ (69)
        cards/ (6)
      items/ (1)
    effects/ (13)
      glsl150/ (13)
    fonts/ (38)
    sound/ (2)
      sfx/ (2)
  config/ (5)  World rules installed in Server/config
  data/ (7)  Critter types, bags and lookup lists
  dialogs/ (829)  Dialogue trees and script calls
  mapper/ (13)  Mapper UI assets and plugin configuration
  maps/ (571)  Map definitions and location registration
    presets/ (2)
  proto/ (56)  Critter and item definitions
    critters/ (34)
      obsolete/ (1)
    items/ (22)
  text/ (10)  Localized message tables
    engl/ (10)
~~~

### Game

Tracked Windows distribution. Use a separate copy for play or editing.

~~~text
Game/ (2453)
  Client/ (299)
    data/ (290)
      art/ (224)
        intrface/ (154)
          cards/ (43)
            enclave/ (1)
            misc/ (1)
            neutral/ (21)
            stealth/ (10)
            unarmed/ (10)
          maps/ (1)
          psycho/ (5)
        inven/ (69)
          cards/ (6)
        items/ (1)
      effects/ (13)
        glsl150/ (13)
      fonts/ (38)
      sound/ (2)
        sfx/ (2)
  Mapper/ (17)
    data/ (13)
  Server/ (2069)
    config/ (5)
    data/ (7)
    dialogs/ (829)
    maps/ (571)
      presets/ (2)
    proto/ (56)
      critters/ (34)
        obsolete/ (1)
      items/ (22)
    scripts/ (588)
      client/ (22)
    text/ (10)
      engl/ (10)
  Tools/ (67)
    Administration/ (4)
      FOCmd/ (1)
      FOMonitor/ (3)
    Converters/ (3)
      ColorConverter/ (1)
      MapConverter/ (1)
      MapperColorTool/ (1)
    Editors/ (50)
      CritableEditor/ (5)
      CritterProtoEditor/ (1)
      CritterTypesEditor/ (1)
      DialogEditor/ (1)
      NPCBatchEditor/ (1)
      ObjectEditor/ (15)
        scripts/ (2)
      TiledMapper/ (3)
      WorldEditor/ (23)
        data/ (6)
        graphics/ (3)
        scripts/ (6)
    Utilities/ (10)
      CharacterPlanner/ (2)
      CleaningTool/ (1)
      CodeGenerator/ (2)
      FEV/ (2)
      MacGyver/ (3)
~~~

### Scripts

Role-specific AngelScript source and shared declarations. Use scripts.cfg to trace registrations.

~~~text
Scripts/ (579)
  Client/ (70)  Client behavior, input bindings, interface and presentation
    client/ (22)
  Mapper/ (16)  Offline editing callbacks and plugins
  Server/ (435)  Rules, quests, locations, NPCs, AI, combat and persistence hooks
    AI/ (16)
    Combat/ (12)
    Locations/ (94)
      Ares/ (1)
      BarterGround/ (1)
      Boneyard/ (5)
      BountyHunters/ (1)
      BrokenHills/ (1)
      Cathedral/ (4)
      Den/ (2)
      Gecko/ (1)
      Glow/ (1)
      Hub/ (2)
      Junktown/ (6)
      Klamath/ (2)
      LandersPoint/ (1)
      LostHills/ (2)
      Mariposa/ (1)
      Modoc/ (2)
      NCR/ (6)
      Navarro/ (3)
      Necropolis/ (1)
      NewReno/ (3)
      NoobCamp/ (2)
      Prospect/ (4)
      Raiders/ (7)
      Redding/ (4)
      SAD/ (1)
      SanFrancisco/ (8)
      SierraCaves/ (1)
      Slaverun/ (8)
      SpecialEncounters/ (4)
      Talchem/ (2)
      Trainyard/ (1)
      Vault13/ (1)
      Vault15/ (1)
      VaultCity/ (4)
    Maps/ (11)
    NPC/ (32)
    Quests/ (20)
      Brotherhood/ (2)
      Scenarios/ (11)
  Shared/ (57)  Cross-role declarations and helpers
    Combat/ (4)
~~~

### Source

Native C++ and C code, embedded engine libraries, SDK and role targets.

~~~text
Source/ (491)
  ASCompiler/ (2)  Standalone compiler used for all script roles
  Client/ (62)  ClientGL entry point, interfaces, messages and client API
  Engine/ (282)
    AngelScript/ (93)  VM sources, public header, add-ons and architecture back ends
      Addons/ (12)
    Cmd/ (9)  FOCmd command-line program and world file readers
      ShowWorld/ (4)
    Core/ (17)  Configuration, startup, window lifecycle, logging and common services
    Graphics/ (17)  Rendering, sprites, animation, cameras and palettes
    Input/ (2)  Input translation shared by graphics programs
    Libs/ (24)  ACM, SHA-2, archive utilities and script preprocessor
      acm/ (3)
      angelscript-preprocessor/ (13)
        build/ (1)
        examples/ (9)
          script/ (4)
            dir1/ (1)
            dir2/ (1)
      minizip/ (4)
      sha2/ (3)
    Network/ (7)  Message layout, buffers, access control and generated protocol inputs
    Resources/ (2)  Asset lookup, decoding and cache management
    Scripting/ (24)  Binding, runtime contexts, native API and script lifecycle
      Bindings/ (13)
    Shared/ (42)  Shared library, platform types, file and archive IO
      DataFile/ (4)
    Windows/ (5)  Icons and executable version resources
      Other/ (1)
    World/ (21)  Shared critter, map, item, craft and simulation code
    cmake/ (8)  Platform flags, common sources and per-target compilation
  Extensions/ (74)  Eight native script libraries, SDK and legacy project inputs
    AngelScript/ (7)
    FOClassic/ (2)
    IntellisenseCreator/ (9)
    MapperUtils/ (5)
    SDK/ (5)
      Example/ (3)
    Utils/ (10)
    buffer_lazy/ (1)
    check_look/ (9)
    client_parameters/ (4)
    client_utils/ (5)
    online_stats/ (7)
    parameters/ (3)
  Mapper/ (23)  MapperGL entry point, commands, interface, map operations and plugins
  Server/ (48)  Authoritative world, jobs, AI, dialogs, persistence and server API
~~~

### Tools

Desktop applications, editor libraries, development utilities, recovery script and vendor binaries.

~~~text
Tools/ (400)
  CritableEditor/ (15)
    Properties/ (5)
  CritterProtoEditor/ (3)
    Resources/ (1)
  DATLib/ (6)
    Properties/ (1)
  DialogEditor/ (2)
  FEV/ (1)
  FOCommon/ (63)
    Controls/ (2)
    Critter/ (2)
    Dialog/ (10)
    Graphic/ (1)
    Items/ (3)
    Location/ (3)
    Maps/ (2)
    Parsers/ (20)
    Properties/ (1)
    Script/ (1)
    Translation/ (1)
    Utils/ (2)
    Win32/ (2)
    WorldMap/ (7)
      EncounterGroup/ (5)
  FOConfig/ (2)
  FOMonitor/ (24)
    Properties/ (5)
  NPCEditor/ (2)
  ObjectEditor/ (38)
    Properties/ (5)
  Resources/ (28)  Deployment templates and editor runtime scripts
    CodeGenerator/ (1)
    CritableEditor/ (3)
    MacGyver/ (1)
    ObjectEditor/ (6)
      scripts/ (2)
    WorldEditor/ (17)
      data/ (6)
      graphics/ (3)
      scripts/ (6)
  ScriptHost/ (13)
    Properties/ (1)
  SessionManager/ (2)  Local world menu and child process lifecycle
  Shared/ (5)  Editor modes, documents, common controls and game paths
  SourceTools/ (8)  Developer-only source metrics and formatting utilities
  ThirdParty/ (11)  External libraries, standalone tools and Java archives
    CSScriptLibrary/ (2)
    Character-Planner/ (1)
    FEV/ (1)
    Ionic.Zip/ (1)
    MacGyver/ (2)
    MapperColorTool/ (1)
    ObjectListView/ (1)
    zlib/ (2)
  TiledMapper/ (45)
    Properties/ (5)
  WorldEditor/ (129)
    Commandline/ (1)
    Controls/ (1)
    Properties/ (5)
    ProtoEditor/ (13)
    Scripting/ (2)
    WorldMap/ (20)
      EncounterGroup/ (10)
  WorldRecovery/ (1)  Restore script distributed with the server
~~~

### cmake

Dependency preparation, engine targets, test wiring, deployment and publication.

~~~text
cmake/ (25)
  Engine/ (12)  Engine configuration, generated headers and version templates
    Modules/ (11)
      Templates/ (4)
~~~

### docs

English project guides, generated inventories and historical references.

~~~text
docs/ (35)
  reference/ (18)
    engine/ (8)
      changelog/ (1)
      docs/ (3)
    tutorials/ (9)
      fodev.net/ (1)
      images/ (8)
~~~

### tests

Native probes, script fixtures, test stages, PowerShell integration checks and log analysis.

~~~text
tests/ (53)
~~~

### third_party

Versioned dependency inputs. Check hashes before changing an archive.

~~~text
third_party/ (14)
  sources/ (14)
~~~

Use `git ls-files -- <directory>` to see individual files. Git ignores empty directories and local caches. For the actual tool executable names, see [the tool table](TOOLS-INTEGRATION.md).
