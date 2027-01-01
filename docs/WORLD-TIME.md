# World clock audit

Baseline 812c2a9 with the current session and slot changes. This inventory separates observed behavior from the private pause controls. The clock belongs to the world. Character selection does not need a playtime counter.

## Clock owners

| Clock | Current readers | Clock behavior |
| --- | --- | --- |
| FastTick, milliseconds | [Server.cpp](../Source/Server/Server.cpp) schedules ordinary saves. The main script loop now uses GameTick. [Critter.cpp](../Source/Server/Critter.cpp) uses it for ping and disconnect timing. [Server.h](../Source/Server/Server.h) exposes it as script GetTick(). | Keep network maintenance running. Gate gameplay callbacks explicitly. Audit uses of GetTick before changing semantics. |
| GetTickCount64 | [Server.cpp](../Source/Server/Server.cpp) schedules automatic slots and hosted shutdown. [LocalSession.cpp](../Source/Client/LocalSession.cpp) uses it for startup timeout. | Preserve lifecycle deadlines. Automatic slot countdowns stop on pause. Manual saves must still work. |
| GameTick, milliseconds | [Timer.cpp](../Source/Engine/Shared/Timer.cpp) subtracts paused intervals. [Map.cpp](../Source/Server/Map.cpp) uses it for turn deadlines and map loops. [Critter.cpp](../Source/Server/Critter.cpp) uses it for action breaks, waiting and dialogue. [MapManager.cpp](../Source/Server/MapManager.cpp) uses it for travel, encounters and following. | These timers run independently of the world multiplier. Travel also limits large processing gaps. |
| FullSecond, world seconds | Timer::ProcessGameTime derives the calendar from elapsed GameTick and TimeMultiplier. Server.cpp dispatches world events. Critter timeouts and script quest deadlines also use this clock. | Advance in deadline order when waiting or sleeping. Avoid jumping past callbacks that schedule another event. |

## Persistence and offline behavior

SaveGameInfoFile serializes the epoch year, calendar through whole seconds and multiplier. LoadGameInfoFile restores those values. InitGameTime reconstructs FullSecond from the calendar and sets a fresh GameTimeTick baseline. There is no elapsed wall-time adjustment for the closed process in that path. Once running, the server can advance before a player enters the map. Separate the startup sample from the first login sample.

SaveTimeEventsFile writes only events marked IsSaved. LoadTimeEventsFile restores their absolute world deadlines and payloads. A rollback restores the old timeline, so an event can fire again on the restored branch. [ServerClient.cpp](../Source/Server/ServerClient.cpp) handles character events separately. Map::EndTurnBased compensates character timers for time spent in combat. The V2 combat snapshot has separate turn state. See [combat verification](COMBAT-AUDIT.md).

## Gameplay review

[Script time macros](../Scripts/Shared/_time.fos) convert REAL_SECOND and related units to world seconds using the multiplier at scheduling time. They do not schedule operating system timers. Inspect content before shortening delays or changing persistence.

| Example | Behavior to review |
| --- | --- |
| [Brotherhood initiation](../Scripts/Server/Quests/Brotherhood/quest_bos_initiate.fos) | e_ResetVar is scheduled for five real hours with persistence enabled. |
| [Tanker](../Scripts/Server/Quests/Scenarios/quest_tanker.fos) | e_reset_quest_var uses six to nine real hours with persistence enabled. |
| [Military base](../Scripts/Server/Quests/Scenarios/quest_mb.fos) | e_DeleteLocation requests 24 real hours with persistence disabled. Check reconstruction on startup before changing it. |
| [Caravans](../Scripts/Server/caravans.fos) | e_Leave and e_Clean use short nonpersistent delays. Check object ownership and restart behavior. |
| [World map](../Scripts/Server/worldmap.fos) | Encounter age uses FullSecond while movement uses GameTick. Test both during travel. |

## Private pause

Space toggles manual pause in a named private game with no console or modal screen. During turn-based combat the [existing turn bindings](../Scripts/Client/client_io.fos) retain priority. Esc opens the game menu. Menus, dialogue, dialogue boxes and barter request pause. In Settings, inventory pause defaults off and focus-loss pause defaults on. Both preferences are stored in Client/Pause.ini under Pause as Inventory and FocusLoss. They apply across local worlds. Hosting, joining and the original unscoped server do not negotiate pause.

[Client.cpp](../Source/Client/Client.cpp) combines independent causes each frame. Closing a menu cannot clear a manual pause. The private channel carries the requested state independently from saves and settings. [Server.cpp](../Source/Server/Server.cpp) synchronizes logic workers, freezes GameTick, updates the calendar and acknowledges the transition. The client mirrors that acknowledgement. Pause is transient and is cleared across sessions.

While paused, critter AI, map processing, simulation garbage collection, global time events, the calendar and the main gameplay loop stop. Server movement, global travel commands, crafting, skill use and selected item commands are suppressed. Dialogue choices and inventory management still need to reach the server. A paused world can therefore change through explicit player interaction. Connection maintenance, shutdown, ordinary recovery commits and manual slot saves continue. The automatic slot deadline shifts by the paused duration. Script GetTick remains real time, so scripts measuring elapsed time directly still require individual review.

The isolated [pause test](REGRESSION.md#private-pause) held a 94-second pause, received a ping acknowledgement, saved a manual slot, verified the overlapping menu and manual causes, then observed one delayed event after resume. It also checked independent menu and inventory pauses. The separate -CheckPauseEdges run opened a billboard dialogue. Two manual saves five seconds apart recorded the moving NPC at (70,27). Movement resumed after dismissal. Injected window focus events exercised both settings. Dialogue branches, barter and physical application switching remain untested.

## World speed and waiting

Planned single-player behavior follows classic Fallout travel. While the party moves on the world map, the world clock advances faster per real second than on a local map. Travel has one fixed rate with no player speed controls. The exact ratio remains open. Distance and movement speed determine elapsed game time.

Advance the server clock as distance is covered. Process timers and encounters in order. On interruption, charge only the time already travelled. Resume the local clock rate on arrival or entry into an encounter. Preserve pause behavior and leave multiplayer timing unchanged.

Test a fixed route against a local clock sample over the same real duration. Check arrival time, a timed quest callback and an encounter partway through the route. Verify that saving and reloading preserves elapsed time without firing callbacks twice.

Waiting until a chosen hour or morning, resting and sleeping remain separate planned actions. Define how each action handles elapsed world time and interruptions before implementation. Preserve scheduled event order and verify each due callback fires once, including across midnight, cancellation and save recovery.

## Verified restart and rollback

The isolated -CheckManualSave -CheckClock run passed all seven logins with two characters and a multiplier of 20. The manual slot recorded second 722940. The later exit commit recorded 722957. After eight seconds offline, the next start hook reported 722957. Restoring the manual slot and waiting again produced 722940 at startup. The saved event deadline remained 728884 in both runs. After checking that deadline, the fixture shortened the delay to one world second. The callback fired once per timeline.

These values are observations from one run. The test compares each generation dynamically. It covers a stopped server, character switches and rollback. The separate pause test covers in-session suspension. Natural five-minute expiration remains untested.

## Reproduction

Follow [world continuity](REGRESSION.md#world-continuity) with -CheckManualSave -CheckClock. The staged script samples start and world_save. Compare the startup clock to the selected generation, including the manual slot before the later exit commit. No test hooks are installed in the game package.
