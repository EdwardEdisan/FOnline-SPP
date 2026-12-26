# Windows x64 build, deployment and test guide

Use the repository root as your working directory unless a section specifies a staged component folder. Run BAT files from Command Prompt. Prefix them with `.\` in PowerShell. The [player guide](Game/README.md) covers an already published package.

## Run without compiling

Install Git and Git LFS. Clone with LFS enabled. In an existing checkout run the following commands.

~~~bat
git lfs pull
Deploy.bat prebuilt
Run-Server.bat
~~~

Wait for `Starting game loop` in `runtime/x64/Server/FOnlineServer.log`. Start `Run-Client.bat` and connect to localhost on 2241. Run `Run-Mapper.bat` to work offline. Use `Deploy-Tools.bat` after deploying the game. Keep your current installation intact when trying another revision.

## Prerequisites

Use Windows x64, Visual Studio with the MSVC x64 desktop C++ toolchain, Windows SDK, CMake, Ninja and Git LFS. The AddressSanitizer component is necessary for ASan. For managed editors install MSBuild, the .NET Framework 4.8 targeting pack and the Framework64 C# compiler. Java is required for Character Planner and FEV. Desktop tests need an interactive Windows session. Graphics tests need a working OpenGL driver.

The BAT scripts locate the compiler environment. For direct CMake commands use the matching x64 developer prompt. [Dependency inputs](docs/DEPENDENCIES.md) come from local archives. If configuration fails, verify hashes, the selected compiler architecture and whether LFS left a pointer in place of an archive.

## Build from source

~~~bat
Build.bat Release
Build-Tools.bat
Check-x64.bat Release
Deploy.bat Release
Deploy-Tools.bat
~~~

`Build-Deploy.bat Release` combines the native build and local deployment. `Build-Config.bat` builds and tests FOConfig independently. Building does not automatically update the tracked Game copy. In particular, both Deploy modes take FOConfig from Game/Client.

| Command | Outputs or action |
| --- | --- |
| Build.bat Release | build/x64 |
| Build.bat Debug | build/x64-debug |
| Build.bat RelWithDebInfo | build/x64-relwithdebinfo |
| Build.bat ASan | build/x64-asan with instrumented targets |
| Build.bat Release client | build/x64/client-test |
| Build.bat Release server | build/x64/server-test |
| Build.bat Release mapper | build/x64/mapper-test with Client, Mapper and Server |
| Build-Tools.bat | build/tools-x64/bin, isolated projects and test programs |
| Check-x64.bat Release | Native test programs, FOCmd, script compilation, cycles and data bindings |

Within each native build directory find the four principal programs under `Source/Engine`, FOCmd under `Source/Engine/Cmd` and eight DLLs under `Source/Extensions`. Generated extension headers are inside the engine build tree. Never combine ASan and Release libraries.

## Deployment and settings

`Deploy.bat` defaults to prebuilt. `Release`, `Debug` and `RelWithDebInfo` select local native binaries. Close programs under runtime/x64 before deploying. See [the file map](docs/DEPENDENCY-MAP.md) for the role of each source.

`Run-Client.bat x64`, `Run-Server.bat x64` and `Run-Mapper.bat x64` select the Release test folders. Ordinary tests use port 2239 and ASan stages use 2242. Confirm the real values in Server.cfg and Engine.cfg, especially on repeat deployments. Never run two server processes against the same folder.

### FOConfig

Close the client. Run the copy of FOConfig beside its configuration files. Set the server name or IPv4 address and a port between 1 and 65535. **Use local server** reads the adjacent server configuration. Save and reopen to verify changes. The supported setup uses English and no proxy. Use the managed tests for unknown keys, unchanged saves, manual scale, concurrent edits and key bindings.

The native engine reads `Engine.cfg`. Scripts use `Client.cfg` for [General], bindings, messages, timers, combat log and loot preferences. Resource lists start at `DataFiles.cfg`. A previous installation may have customized lists. Compare these manually before updating. The deployment script recognizes specific unchanged earlier lists by hash.

### Server data conflicts

`server-data.sha256.csv` in the deployment records previous hashes. If a file differs on both sides or diverges without a known baseline, preserve both files. Compare them with the intended source in Content or Scripts, reconcile the edit and deploy again. Deleting the manifest discards useful evidence. Client resources and editor templates have different update rules.

## Verification

Use the [regression report](docs/REGRESSION.md) to distinguish automated checks from manual coverage. These commands assume that Release and tools are already built.

~~~powershell
.\Check-Scripts.bat
.\tests\TestStageGame.ps1
.\tests\TestDeployServerData.ps1
.\tests\TestScriptRoles.ps1
.\tests\TestScriptCycles.ps1
.\tests\TestScriptBindings.ps1
.\tests\TestContent.ps1 -Port 36311
.\tests\TestCarTransfer.ps1 -Port 36310
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File tests/TestCritableEditor.ps1
~~~

Check-Scripts runs the deployed compiler. Review check-*.log under runtime/x64/Server. Check-x64 uses source scripts, writes role logs under build/x64/script-check and exercises the native ABI, buffer, file, PNG, media, script engine and preprocessor fixtures. Check bindings in the relevant map or dialog after a registration change.

### Graphics and audio

Run the following in the corresponding staged application directories. Keep the mapper's sibling Client and Server folders in place.

~~~bat
ClientGL.exe --GraphicsSmoke 30 --CheckBorderless --ScreenWidth 1280 --ScreenHeight 800 --FileLog
ClientGL.exe --GraphicsSmoke 60 --CheckHud --FileLog
ClientGL.exe --GraphicsSmoke 60 --CheckInventory --FileLog
ClientGL.exe --GraphicsSmoke 6 --CheckWorldmap --ScreenWidth 1920 --ScreenHeight 1080 --InterfaceScale 125 --FileLog
MapperGL.exe --Map landersp_Gate --GraphicsSmoke 30 --CheckScale --CheckSpr --CheckShaders --CheckCamera --CheckScene --ScreenWidth 1024 --ScreenHeight 768 --InterfaceScale 0 --FileLog
~~~

Check clientlogs or Mapper.log for the expected frame count and check-specific success markers. Compare the actual viewport, logical dimensions and hit testing at automatic and manual scales. For a high-resolution test use 3840 by 2160 with InterfaceScale 0. The scene probe writes GraphicsScene.png. Inspect the camera, overlays and UI at window edges. Keep visual checks out of timed runs.

At the repository root use the following for profiling. The client needs a running isolated server, an initialized cache and a configured test character on the expected map. The default client map PID is 595. A menu-only run is invalid. The PowerShell sampler needs English GPU Process Memory counter names.

~~~powershell
.\tests\MeasureGraphicsX64.ps1 -Directory build/x64/client-test -Component ClientGL
.\tests\MeasureGraphicsX64.ps1 -Directory build/x64/mapper-test/Mapper -Component MapperGL -Map landersp_Gate -Resolution 1024x768 -Uncapped -Warmup 600 -Frames 1800
~~~

Keep the same driver, scene, resolution, warm-up, cap and sample length across runs. Compare median and p99 across multiple runs, frame count and GPU memory. A disconnect or script exception invalidates a connected profile. The media fixture checks decoding. Verify actual PortAudio output separately on a real device, including device changes, mute, volume and shutdown.

### Memory, restart and server stability

~~~bat
cmake --build --preset release-x64 --target check-script-restart
cmake --build --preset release-x64 --target check-script-memory
cmake --build --preset release-x64 --target check-world-memory
cmake -DPROFILE=Release -DSECONDS=180 -Dstability_port=36314 -P tests/CheckServerStability.cmake
Build.bat ASan
Check-x64.bat ASan
cmake --build --preset asan-x64 --target check-script-memory
cmake --build --preset asan-x64 --target check-world-memory
cmake -DSECONDS=180 -Dstability_port=36316 -P tests/CheckServerASan.cmake
~~~

Stage the ASan server first with `Build.bat ASan server` if the ASan test runtime is absent. Launch from its staged directory so the sanitizer runtime is available. Separate the initial compilation period from the measured game loop. Inspect process exit status, sanitizer reports, final world commit and shutdown markers. For an extended run, use `Server.exe --Start --FileLog --SmokeTest 3600` on an isolated server. Analyze its log using `cmake -DLOG=path/to/FOnlineServer.log -P tests/MeasureServerMemory.cmake`.

For compiler warnings capture a fresh build log and run `cmake -DLOG=build/warnings.log -P tests/MeasureEngineWarnings.cmake`. Add `-DBY_FILE=ON` to group by file. An incremental build covers only units rebuilt in that invocation.

## World saves and recovery

WorldSaveTime controls the periodic interval in minutes. The source default is 60. Normal server shutdown requests a final save. Keep `save/worldNNNN.fo`, `save/clients`, bans and backups together. Always verify completion in the server log.

1. Stop the server and back up the entire save and save-backups directories outside the installation.
2. From the repository root run `.\runtime\x64\Server\Restore-World.ps1 -Generation current`. Substitute `previous` for the older backup. For another installation run the copy beside its Server.exe.
3. The script preserves the prior save in a recovery directory. Verify the loaded world number and a known character change on restart. Keep the recovery copy until both are confirmed.

Use only a stopped **test** server with an existing world for destructive recovery exercises. Substitute a real test world filename.

~~~powershell
.\tests\TestWorldRecoveryX64.ps1 -ServerDirectory build/x64/server-test -Port 36313
cmake -DWORLD=build/x64/server-test/save/world0001.fo -P tests/CheckWorldX64.cmake
cmake -DWORLD=build/x64/server-test/save/world0001.fo -DDIRECT_SAVE=ON -P tests/CheckWorldX64.cmake
~~~

## Publish and validate

Run a complete native Release build, Check-x64 and Build-Tools before publication. Choose new paths under build.

~~~powershell
.\cmake\PublishGame.ps1 -Destination build/ui-candidate
.\tests\TestToolWindows.ps1 -Stage build/ui-candidate
.\cmake\PublishGame.ps1 -Destination build/release-candidate
~~~

Launching applications creates local state. Compare the untouched candidate to Game before replacing any files. Check LFS, all EXE and DLL locations, FOConfig, Java dependencies and both sets of server scripts and data. Exclude logs, caches, saves, backups and test fixtures. `cmake -P cmake/SyncPrebuilt.cmake` compares four engine EXEs and eight DLLs with the local Release build. `-DUPDATE=ON` writes those files into Game. See [tool publication](docs/TOOLS-INTEGRATION.md) for managed outputs.
