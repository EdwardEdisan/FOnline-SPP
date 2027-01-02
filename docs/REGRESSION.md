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
| Travel and companion combat | [TestFieldCombat.ps1](../tests/TestFieldCombat.ps1) with a disposable ID 1 fixture | Run with and without -Travel. Repeat without travel with -TurnSeconds 90. Verify [V2 combat restoration](COMBAT-AUDIT.md#v2-combat-snapshots), partial AP and a subsequent companion turn. |
| Two-client combat | [TestDuoTurn.ps1](../tests/TestDuoTurn.ps1) with a [disposable fixture](COMBAT-AUDIT.md#stage-45-two-client-regression) | Test reconnect, unlimited disconnect and NPC attack independently. Inspect staged HUD captures. |
| Live sandbox | Add -CheckLiveRules to the player turn fixture | Change mode and seconds from the menu during a turn. Verify server confirmation, manual completion, eligibility after battle and the saved file. |
| Player turn limit | [TestNativeWorldMenu.ps1](../tests/TestNativeWorldMenu.ps1) with -CheckSoloTurn, -FixtureSave, -TestName and -TestPassword | Use a disposable local-map fixture with actor ID 1. The staged script forces a turn. Verify input after 32 seconds and manual completion despite a three-second multiplayer setting. Check-x64 covers wraparound and reconnect arithmetic. |
| World combat mode | [TestWorldCombat.ps1](../tests/TestWorldCombat.ps1) after Build.bat Release | Check server script mode on original, named, real-time restart and fresh worlds. Exercise actual attacks separately. |
| Host World | [TestHostWorld.ps1](../tests/TestHostWorld.ps1) after Build.bat Release with -FixtureSave, -TestName, -ObserverName and -TestPassword | Requires a private IPv4 interface and two disposable accounts sharing a test password. Opens a temporary LAN listener permitting this machine as the guest. Verify invalid address handling, cancelled review, 17-second setting, guest login over the local LAN address, cancellation via Esc, confirmation via Y, delivery of the five-second game message, private reload on loopback and restored Sandbox editing. Physical LAN testing on two machines is skipped. |
| Direct join | [TestJoin.ps1](../tests/TestJoin.ps1) after Build.bat Release | Use a free loopback port. Exercise address validation, empty form rejection, keyboard input, standalone cache transfer, login exit, return to menu, separate caches and server lifetime. For authenticated coverage add -FixtureSave, -TestName, -ObserverName and -TestPassword with two disposable characters sharing a test password. Reserve the selected port and the next one. Verify refusal on the idle private port, retry on the dedicated port, the second player staying connected and private login after return. LAN coverage remains separate. |
| Native menu | [TestNativeWorldMenu.ps1](../tests/TestNativeWorldMenu.ps1) after Build.bat Release | Exercise keyboard creation, login, return, A to B to Continue (B) to A, stable HWND, sandbox edits from 60 to 65 seconds in A and cancellation in B, cancelled deletion, removal of A and preservation of both sets of world files. Keep character login and fullscreen checks separate. |
| Windows Forms fallback | [TestSessions.ps1](../tests/TestSessions.ps1) after Build.bat Release | Passed with two world names, including Unicode. Tested metadata, list rows, A ? B ? A, cancellation, duplicate launch rejection, occupied port, simulated client failure and final commits. A separate owner-exit test saved OwnerTest and stopped the writer. |
| Named worlds | [TestWorldIds.ps1](../tests/TestWorldIds.ps1) after Build.bat Release | Passed on the working tree based on 80ab139. A used the save manager, B used direct writes. Verified independent generation numbering, invalid ID rejection, interrupted publication, targeted recovery, missing world detection and original layout isolation. See [populated world checks](SESSION-AUDIT.md#named-world-follow-up). |
| World memory | check-world-memory | Release and ASan reported zero outstanding NPCs, items, item contents, maps and locations |
| Asset and inventory checks | Git LFS fsck for objects and pointers, archive digest comparison, GetNativeInventory.ps1 | Passed. All 461 native rows matched the recorded path and target sets |

## Manual world saves

Build both Release targets with Build.bat (server and client). In a named private session, choose Esc > Sandbox > Save. Enter an optional title and confirm Save. A blank title uses the generated Manual-YYYYMMDD-HHMMSS-mmm identifier in UTC. This saves the simulation and roster. Apply pending Sandbox edits separately. A world previously marked hosted still rejects rollback.

Add `-CheckManualSave` to TestWorldContinuity.ps1 below. The test requests a slot while connected, checks the client acknowledgement and a separate shutdown commit, then uses that slot for the offline recovery and replay checks. The harness stages ClientGL.exe as FOnline.exe to use the latest client build. Check the menu button visually in a separate interactive run.

## Slot browser

Open Load Game, choose a named world and select Slots (L). During private play, use Esc > Sandbox > Load (L). The browser sorts by creation time, newest first, and shows local dates, types and titles. Scroll, use the arrows or click a row. Enter reviews a restore. Y confirms and Esc cancels. Loading from the main menu starts the world at login. Loading while playing reconnects the current player.

During private play, select a manual slot and choose Overwrite (O) or Delete (Del). Both require confirmation. Overwrite publishes a new verified generation with the same display title before archiving the old directory. Delete moves the slot out of the browser. Archived slots under Server/Worlds/<id>/slot-archive still consume space. Managed slots remain under rotation control. Display labels in title.txt are optional UTF-8 metadata outside the gameplay checksum.

TestNativeWorldMenu.ps1 -CheckReload exercises naming, overwrite cancellation, replacement, removal, live restore and a second launch from Load Game. Use the same disposable fixture as for -CheckContinue.

## Continue selection

Build the Release client and server. Run TestNativeWorldMenu.ps1 with -CheckContinue and the disposable -FixtureSave, -TestName and -TestPassword arguments. The fixture must have a numbered world and working login. The test stages four worlds, including a publishing marker, a truncated latest file and misleading timestamps on older generations. It exercises Continue after a clean exit and after restoring a backdated slot. Run TestHostWorld.ps1 -CheckGuestProgress separately for private restart after hosting.

Continue displays the name of the most recent eligible world. Each world contributes only the highest numbered live file from world0001.fo through world9999.fo. The client checks the header, version and trailer before launch. The server performs full validation. If a save fails that validation, inspect the server log before recovery. Continue never rewrites damaged worlds or loads an earlier generation behind the player's back. Restoring a slot updates the live file timestamp while retaining the slot timestamp.

## Automatic slots and retention

Open Sandbox during world creation, with F2 on a named world or through Esc in private play. Click Autosave or press Tab. Select a row with the mouse or arrow keys. Type numbers, erase with Backspace and toggle location saves with Space. Apply saves only the displayed page. Defaults resets that page for review. When creating a world, applied settings remain in the draft until creation.

Live edits take effect after server acknowledgement. Changing the interval restarts its countdown. Changing only retention preserves the countdown. Rotation occurs after the next successful save of each type. The server rejects live edits if the effective policy has changed on disk since startup.

A named private session reads optional `Server/Worlds/<id>/autosave.ini` at startup. Create it as plain ASCII to override these defaults. Restart after external edits only.

```ini
[Slots]
IntervalSeconds=600
OnLocationChange=1
AutoKeep=3
QuickKeep=3
```

The real-time interval accepts 0 through 86400 seconds. Zero disables timed slots. Set OnLocationChange to 0 to disable transition slots. Successful player transfers between locations or to and from the global map queue a snapshot. Transfers within a location do not. Nearby requests can coalesce. A transition resets the interval. The ordinary server save schedule continues independently.

Keep counts accept 0 through 100 per type. Zero retains all slots of that type. Only slots created with the managed marker participate. A new verified slot triggers rotation of older timestamps of its type. Manual slots, preexisting unmarked quicksaves and recovery archives remain untouched. Damaged slots may require separate cleanup. Worlds marked hosted still reject rollback.

Run TestNativeWorldMenu.ps1 -CheckAuto with disposable ID 1 credentials and a local-map fixture. This enables a two-second interval from the live menu and checks preservation of unrelated keys, a transfer to the global map, one manual save and three quicksaves with both limits set to two.

## Quick saves and loads

In a named private game with menus and console closed, press F5 to create a Quick-YYYYMMDD-HHMMSS-mmm slot (UTC). F9 opens confirmation for the highest timestamp in this world. Y restores the entire world. Esc cancels confirmation. Use Load to select an older retained slot. Shift+F5 expands the message panel and Shift+F9 toggles player awareness in both modes. Unmodified F5 and F9 have no default multiplayer action.

Use TestNativeWorldMenu.ps1 with -CheckQuick and the same disposable login arguments as -CheckReload. The test sends Shift+F5 and Shift+F9 twice and checks the panel returns to its initial state without creating slots. It then sends F9 before any save, then F5 twice, F9 and Y. It checks that two slots exist and the restarted server loads the newer generation.

## Load from a running private game

Choose Esc > Sandbox > Load (L). Use Previous and Next or the arrow keys, then Load or Enter. Esc cancels the confirmation. Choose Restore or press Y to save the current world and restore the selected slot for all characters. The client waits for a clean shutdown and successful offline restore before restarting and attempting one login. If restore fails, inspect the slot offline. Closing the client during restoration allows the offline process to finish without restarting play.

Run TestNativeWorldMenu.ps1 with -CheckReload, -FixtureSave, -TestName and -TestPassword using disposable accounts. The test checks for two map loads in one client, the archived previous save and the exact generation in the new server log.

## Offline world slots

Build with `Build.bat Release server`. From the staged Server directory with the server stopped, use a disposable named world with a clean commit and matching current backup.

```powershell
.\Server.exe --WorldId Fixture --SaveSlot Before
.\Server.exe --WorldId Fixture --ListSlots
.\Server.exe --WorldId Fixture --VerifySlot Before
.\Server.exe --WorldId Fixture --LoadSlot Before
```

Names start with an ASCII letter or digit and allow letters, digits, underscores and hyphens up to 48 characters. Avoid Windows device names. Use the original spelling for verification and loading. Creation never overwrites a slot. Exit code 2 indicates rejection or storage failure. Listing reports names only. Verify checks the generation and SHA-256 checksum with the world ID and slot name.

Each slot under `Worlds/<id>/slots` includes a single committed world and the client files with password fields cleared. Restore requires matching roster and character IDs, preserves current credentials and retains the old save and backups in `save-recovery-slot-N`. Keep these archives private. No automatic pruning runs. A pending `.slot-restore` is resolved on next named server startup. Worlds marked `hosted` reject restore. Older hosting history cannot be inferred from this marker.

Add `-CheckSlots` to TestWorldContinuity.ps1 below. The test saves after the first login, advances three phases, checks duplicate and invalid names, corruption, locking and interrupted restore, then restores, saves again and replays the remaining three phases. It also checks rejection after marking the disposable world as hosted.

## Gameplay controls

Build Release ClientGL and Server. Run `tests/TestNativeWorldMenu.ps1 -CheckControls` with `-FixtureSave`, `-TestName`, `-TestPassword` and a free `-Port`. Use an unmodified local-map fixture. The test opens Settings, cancels and confirms an I/C conflict, moves F5 to J and checks Shift+F5. It opens and closes inventory and character screens, restarts, verifies the stored layout and cancels then confirms reset before testing the originals.

Run `tests/TestHostWorld.ps1 -CheckControls` separately with the same arguments and `-ObserverName`. The staged host uses the same I/C swap and opens inventory with C. Check the guest login, shutdown notice and private restart. This uses two clients on one computer. Check mouse selection, custom script bindings, text entry and unusual resolutions manually.

## Quest clock

Build Release client and server. Run `tests/TestNativeWorldMenu.ps1 -CheckQuestClock` with a disposable `-FixtureSave`, `-TestName`, `-TestPassword` and free `-Port`. Use character 1 on a private local map with 40 traversable world units west of the exit. The staged test invokes the Brotherhood death handler at stage 12, runs the pause and manual save checks, then reopens the live world after clean shutdown. It disables random encounters for the second run. Check `quest-before.log` and `Server/FOnlineServer.log` for state 30 across restart and exactly one transition to 12 between movement steps at the original deadline. This does not restore the manual slot or change characters.

## Private travel effects and combat pause

Use the same Release fixture arguments as the quest clock check. Run each switch separately with `tests/TestNativeWorldMenu.ps1`.

- `-CheckEffects` uses 65 traversable units west of the spawn, a solo walker with default drug duration and unmodified Intelligence below the cap. The staged scripts suppress random encounters. Verify six poison ticks, 13 HP lost, Intelligence returning to baseline and Mentats callbacks at 36000 and 36120 elapsed game seconds.
- `-CheckCombatPause` needs space for the two [field actors](../tests/FieldCombat.fos). The staged NPC clears idle wait at turn start to avoid forfeiting its action. Hold the menu open for five seconds. Check the actor ID and game tick, server pause and resume timestamps and the same NPC's turn-end callback before accepting the next actor. A zero actor ID between turns is insufficient.

## Travel time

Run `tests/TestFieldCombat.ps1 -Benchmark` with the same fixture and login arguments as the travel test. Use character 1 with 120 traversable units west of the spawn. Each trial starts from a fresh save copy. The staged script disables random encounters and sets Outdoorsman to 0 or 100 on foot and in a fully repaired buggy with identical fuel. Compare steps between the same endpoints. Elapsed milliseconds include scheduling jitter.

`TestNativeWorldMenu.ps1 -CheckWorldRest` requires three distinct intermediate clock minutes while moving before testing the rest restriction.

Run `tests/TestFieldCombat.ps1 -Travel -PrivateTravel` with disposable -FixtureSave, -TestName, -TestPassword and a free -Port after building Release Server and ClientGL. Repeat with -Travel alone for the standalone control. Use the local-map field fixture with player ID 1 and standard movement settings. The private probe requires exactly 7200 seconds over four steps. Check the one-shot deadline at +35, recurring callback at +100, +200 and +300, personal timer at +125 and nested callback at +150. The standalone control expects ordinary elapsed time. Both sample the local clock after an encounter. Compare the calendar delta with GetTick elapsed milliseconds, allowing for whole-second rounding. Require scale 1 from the first private local sample. The standalone control uses the world rate. TestHostWorld.ps1 -CheckGuestProgress also checks that a private restart uses scale 1 and reopening the world to guests retains its original scale. The existing combat check also requires a player turn. Inspect FIELD step, deadline, local and encounter in the staged travel.log if a random encounter does not start combat.

Run `tests/TestFieldCombat.ps1 -Route` with the same fixture arguments and fresh ClientGL and Server binaries. Use a disposable local-map character with a passable westbound route. The staged [route probe](../tests/Route.fos) suppresses random encounters for this scenario. It checks arrival, a client stop command, ordinary time while stationary, then shutdown during another leg. Compare the final position, completed step count, startup clock and pending deadline across route.log and routeReload.log. The client sets a new destination after reconnect. The event must fire exactly once at its original deadline. The automated client sends the stop command directly. Check the moving marker hit area separately with the mouse.

## Pip-Boy rest

Build Release client and server. From the repository root run `tests/TestNativeWorldMenu.ps1` separately with `-CheckRest` and `-CheckWorldRest`. Supply a disposable `-FixtureSave`, `-TestName`, `-TestPassword` and free `-Port`. Character 1 starts outside combat on a local map with space for a companion.

Run the same command with one `-RestTrial` value per installation. Use a clean character with positive Healing Rate, normal drug duration, no poison and no prior rest credit.

| Trial | Expected result |
| --- | --- |
| `Partial` | Two hours without healing, clean exit, then one Healing Rate increment after one hour in the reopened world. |
| `Poison` | Level 11 at 100 HP. Six poison ticks cost 13 HP. Three hours finish with one Healing Rate increment and zero poison. |
| `Companion` | Give a follower 10 HP and poison level 11. Verify that its first tick leaves 6 HP, interrupts party rest and preserves the player's HP. |
| `PoisonEdge` | Level 11 at 10 HP. The first tick leaves 6 HP, interrupting before the next 3 damage. |
| `PoisonLimit` | Level 11 at 9 HP. Rest returns Unsafe with zero elapsed time. |
| `Drug` | Two six-hour requests span the normal ten-hour Mentats effect. Inspect the staged server log for the stat change and expiry. |
| `Enemy` | An NPC remembers the player as an enemy. Rest returns Unsafe without advancing. |
| `Combat` | Start a solo turn and check for Unsafe with zero elapsed rest. |

- The local test clicks the clock and monitor rows. It checks three one-hour rests, damage interruption, Esc and healing the party with the staged [companion probe](../tests/RestProbe.fos).
- The world map test waits until midnight and 06:00 and requests rest during travel. Check the client log for the rejection test passing.
- Run `tests/TestHostWorld.ps1 -CheckRegen` with the host fixture arguments to verify positive HP regeneration on a hosted server. Run `-CheckGuestProgress` separately.

Check staged client and server logs for failures. Test injections affect only the isolated installation.

## Private pause

Build both Release binaries. Run TestNativeWorldMenu.ps1 with -CheckPause and a disposable -FixtureSave, -TestName and -TestPassword on a local map outside combat. The fixture schedules one eight-second event. The client holds Space pause for 94 seconds, opens and closes the menu, saves, resumes, then tests independent menu and inventory pauses. Check the server log for matching pause and resume clocks, a ping acknowledgement, a manual slot and exactly one event callback after resume. Run -CheckLiveRules separately for combat and TestHostWorld.ps1 -CheckGuestProgress for hosting.

Run `tests/TestNativeWorldMenu.ps1` separately with `-CheckPauseEdges` and the same fixture arguments. Use a disposable map with room for a nearby NPC to walk. The staged [fixture](../tests/PauseEdges.fos) starts a dialogue. Two manual saves must record the same NPC position with movement before and after the pause. The client invokes the window focus handlers with focus pause enabled and disabled. On failure inspect PAUSE_MOVED, PAUSE_POSITION and pause transitions in the staged server log. Discard the staged copy after inspection.

## World continuity

Add `-CheckClock -CheckManualSave` to TestWorldContinuity.ps1 for the [clock audit](WORLD-TIME.md). Use a disposable local-map fixture. StageWorldContinuity.ps1 inserts logging in start and world_save only in the staged copy. The script waits eight seconds with the server stopped before each phase 1. Startup must match the exact saved FullSecond and TimeMultiplier for the expected generation. A normal restart selects the final commit even when a transition produced an intermediate autosave. After rollback, compare the manual generation instead. The test checks the original event deadline, then deliberately reschedules the test callback one world second ahead. It does not measure natural expiration over five minutes.

Run from the repository root after a Release build. Supply a disposable save with two existing local-map characters (IDs 1 and 2) and their common test password. Use the same build for the client, server and extensions. Run the hosted check on a trusted LAN with a private IPv4 interface. Both clients run on one PC.

```powershell
$fixture = @{
    FixtureSave = 'build/duo/Server/save'
    TestPassword = $env:SPP_TEST_PASSWORD
}
.\tests\TestWorldContinuity.ps1 @fixture -FirstName AsterVale -SecondName BirchHill -Port 36645
.\tests\TestHostWorld.ps1 @fixture -CheckGuestProgress -TestName AsterVale -ObserverName BirchHill -Port 36646
```

[StageWorldContinuity.ps1](../tests/StageWorldContinuity.ps1) injects [WorldContinuity.fos](../tests/WorldContinuity.fos) into the staged server. The private check launches the native client four times (A, B, A, B) and verifies each previous generation loads. On map entry A puts a crowbar into a bag on the map. B visits the bag and takes it. The test compares item ID, inventory count against each character's baseline, empty bag and distinct personal quest values. The hosted variant repeats the exchange with B as guest, loads privately as A, then reopens the same world for B.

The event check uses a persistent event with the crowbar ID as payload. It compares the absolute deadline before shortening the delay to one game second on A's return. The final B login checks a saved callback count of one. A completed event's number can be reused after restart, so compare the payload as well. Transfers and quest changes are scripted for this fixture. These checks do not exercise manual inventory controls or a character selection UI.

## Host World on two machines

Skipped by project decision. This procedure is retained for reference only.

Use two disposable installations of the same build on a trusted LAN. Use a named test world with separate fixture characters. Record the host port and both computers' LAN IPv4 addresses. Do not expose the game port to the Internet.

1. Start the world privately on A. Confirm that B cannot enter via A's LAN address. Close the world normally.
2. Host on A with a different guest address from B's. Confirm B cannot reach the world. Reopen with B's address. Join from B using A's address and the displayed port. Confirm both characters are in the same world.
3. On B put a known item in a shared container. On A select Exit, then Stay. Verify both characters can still act and B received no shutdown notice.
4. Confirm End session on A. Check the game message on B before disconnect. Verify the host returns to the menu after saving. Record whether the client reports a socket reset at shutdown.
5. Continue privately on A. Check the item, move it to another shared container and verify B cannot enter. Save and reopen explicitly for B. Check the original guest character and the item's new location.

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
