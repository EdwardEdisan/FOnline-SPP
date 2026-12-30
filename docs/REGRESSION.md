# Windows x64 regression report

Run date on the test machine: 26 December 2026. Baseline [d7a5509](https://github.com/EdwardEdisan/FOnline-SPP/commit/d7a5509) plus one build fix in cmake/AddressSanitizer.cmake. The tree was clean at the start. Tests used isolated directories under build, including a checkout exported from the index. No player installation was used. Commands below assume the repository root and [build prerequisites](../BUILD-x64.md).

## What failed and how it was retested

- The first ASan check failed linking FOCmd with LNK2038 and LNK1319. Shared and App.cpp disagreed on the MSVC optional annotation setting. Adding FOCmd to the instrumented targets put the executable and Shared on the same settings. The repeated ASan check passed, including FOCmd V1 and extension unload. Release behavior was unchanged.
- The first connected graphics profile had no server listening. The next attempts connected but did not enter the required game scene. Copies of a paired test client and server entered a local map with PID 2. The default profiler expected 595 and correctly rejected that scene. Repeating with `-MapPid 2` produced a valid profile. This run did not measure the client on PID 595.

## Test matrix

| Coverage | Reproduction | Observed result |
| --- | --- | --- |
| Native configurations | Build.bat and Check-x64.bat for Release, Debug, RelWithDebInfo and ASan | Passed all four after the ASan fix |
| Native fixtures | check-x64-tools, check-x64-buffers, check-graphics-resources | Passed file handle and DAT paths, PNG channels and truncated input, FOCmd V1, media, ABI compilation, buffers, graphics and native AngelScript calls |
| Script roles | Check-x64.bat Release and tests/TestScriptRoles.ps1 | 311 server, 61 client and 13 mapper modules. The role index lists 362 distinct modules, 84 script bindings and 113 content targets |
| Script behavior | Compiled compatibility, retention, CarTracker, cycle and binding tests | Passed. Context-pool rollback, exception recovery and preprocessor checks also passed. See diagnostics below |
| Individual stages | Build.bat Release client, server and mapper | Passed all three |
| Deployment | TestStageGame.ps1, TestDeployServerData.ps1, Deploy.bat prebuilt, Deploy.bat, Deploy-Tools.bat, Check-Scripts.bat | Passed. Repeated deployment preserved the local Engine.cfg marker |
| Tools | Build-Tools.bat, TestCritableEditor.ps1 and TestToolWindows.ps1 | FOConfig, four editor round trips, 7,560 critical table values and 18 window launches passed |
| Integration | TestCarTransfer.ps1 and TestContent.ps1 | Transfer callback passed. Exported edits were staged, server started and MapperGL opened ares_enter |
| Publication | PublishGame.ps1 into a new directory | All 2,453 expected Game paths present. Windows were tested on a disposable copy |
| World | TestWorldRecoveryX64.ps1, CheckWorldX64.cmake with save manager and DIRECT_SAVE | The corruption test restored world0043.fo and clients. Both save paths reloaded world0041.fo and shut down cleanly |
| Stability | CheckServerStability.cmake and CheckServerASan.cmake | Both passed 120 seconds of game-loop observation. This excludes startup time |
| Bytecode restart | Release check-script-restart | Fresh process restored the mob cache and completed shutdown |
| Script memory | check-script-memory | Release and ASan returned zero outstanding AngelScript blocks after shutdown |
| Live sandbox | Add -CheckLiveRules to the player turn fixture | Change mode and seconds from the menu during a turn. Verify server confirmation, manual completion, eligibility after battle and the saved file. |
| Player turn limit | [TestNativeWorldMenu.ps1](../tests/TestNativeWorldMenu.ps1) with -CheckSoloTurn, -FixtureSave, -TestName and -TestPassword | Use a disposable local-map fixture with actor ID 1. The staged script forces a turn. Verify input after 32 seconds and manual completion despite a three-second multiplayer setting. Check-x64 covers wraparound and reconnect arithmetic. |
| World combat mode | [TestWorldCombat.ps1](../tests/TestWorldCombat.ps1) after Build.bat Release | Check server script mode on original, named, real-time restart and fresh worlds. Exercise actual attacks separately. |
| Native menu | [TestNativeWorldMenu.ps1](../tests/TestNativeWorldMenu.ps1) after Build.bat Release | Exercise keyboard creation, login, return, A to B to Continue (B) to A, stable HWND, sandbox edits from 60 to 65 seconds in A and cancellation in B, cancelled deletion, removal of A and preservation of both sets of world files. Keep character login and fullscreen checks separate. |
| Windows Forms fallback | [TestSessions.ps1](../tests/TestSessions.ps1) after Build.bat Release | Passed with two world names, including Unicode. Tested metadata, list rows, A ? B ? A, cancellation, duplicate launch rejection, occupied port, simulated client failure and final commits. A separate owner-exit test saved OwnerTest and stopped the writer. |
| Named worlds | [TestWorldIds.ps1](../tests/TestWorldIds.ps1) after Build.bat Release | Passed on the working tree based on 80ab139. A used the save manager, B used direct writes. Verified independent generation numbering, invalid ID rejection, interrupted publication, targeted recovery, missing world detection and original layout isolation. See [populated world checks](SESSION-AUDIT.md#named-world-follow-up). |
| World memory | check-world-memory | Release and ASan reported zero outstanding NPCs, items, item contents, maps and locations |
| Asset and inventory checks | Git LFS fsck for objects and pointers, archive digest comparison, GetNativeInventory.ps1 | Passed. All 461 native rows matched the recorded path and target sets |

## Render checks

ClientGL and MapperGL passed the Release borderless probe. Release and ASan ran the HUD, inventory, world map, scale, sprite and mapper camera and scene probes. The mapper loaded landersp_Gate. Visual smoke checks and timing samples were separate runs.

| Application | Scene | Warm-up / measured | Mean ms | p95 ms | p99 ms |
| --- | --- | ---: | ---: | ---: | ---: |
| ClientGL | Connected test map PID 2 | 180 / 480 | 17.275 | 18.607 | 19.125 |
| MapperGL | landersp_Gate | 180 / 480 | 17.304 | 18.321 | 19.760 |

Both timing runs reported 1520 × 800, FixedFPS 60 and VSync off. Other tests were running on the machine. These measurements establish that the profiler captured frames in the specified scenes. They are not a benchmark comparison.

## Findings to keep visible

- The role index still reports three content targets for review. See [the source records](SCRIPT-MODULES.md#content-references-requiring-review). No active registration was established for those files.
- The binding tool emitted 573 diagnostics and counted 4,094 incomplete map fields, including unused editor fields. These counts match the earlier baseline. Review the actual records under build/x64/script-check before attributing any item to a defect.
- The preview test resolved 846 of 861 prototypes. The remaining 15 match the earlier count. Compiler conversion warnings and CMake dependency deprecations were also observed.
- The memory tests check selected counters and shutdown paths. The 120-second stability samples cannot establish long-term memory behavior. Full manual quest completion, every interactive editor action, audible device switching, a complete animated 3D fixture, and a long multiplayer soak were outside this run.

## Reproduction and evidence

The [build guide](../BUILD-x64.md) lists commands, ports and expected folders. The local run retained logs under `build/reg-d7a5509` and generated server logs under the configuration-specific build directories. These folders are intentionally outside Git. Use the first failure log together with the retry log. For a connected profile provide a test character in the expected scene and pass its actual PID. Do not publish account files, caches or worlds.
