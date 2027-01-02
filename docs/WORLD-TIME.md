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
| [Brotherhood initiation](../Scripts/Server/Quests/Brotherhood/quest_bos_initiate.fos) | On Chris death at stage 12, LVAR 5605 becomes 30. The saved e_ResetVar returns only that pending stage to 12 after REAL_HOUR(5). At private local rate 1 this is 18000 world seconds. |
| [Tanker](../Scripts/Server/Quests/Scenarios/quest_tanker.fos) | The saved repeat cooldown uses REAL_HOUR(6 to 9). The terminal stores an absolute GAME_HOUR deadline. The cooldown callback returns without retry if GetCritter cannot resolve the player. Test absent owners separately. |
| [Military base](../Scripts/Server/Quests/Scenarios/quest_mb.fos) | The surface map q_mb_sur binds _MapInit. On reload RunInitScriptMaps calls ParseScript with firstTime=false. _MapInit ignores this flag and schedules a fresh REAL_HOUR(24). The original event and its 30-minute owner retry are unsaved. Repeated loads can postpone cleanup. |
| [Caravans](../Scripts/Server/caravans.fos) | e_Leave and e_Clean use short nonpersistent delays. Check object ownership and restart behavior. |
| [World map](../Scripts/Server/worldmap.fos) | Encounter age uses FullSecond while movement uses GameTick. Test both during travel. |

### Quest deadline audit

The table and following checks cover registered server scripts. A REAL delay is converted once when scheduled. The same five hours correspond to 360000 world seconds at multiplayer rate 20. Changing maps does not rescale a saved event. Private rest and travel consume the world seconds remaining.

- [Brahmin run](../Scripts/Server/Quests/Scenarios/quest_brahmin_run.fos) stores absolute deadlines in LVAR 8402. The player check uses strict greater-than, so equality still blocks entry for one calendar second. The herdsman uses a separate owner and ten-second delay.
- [NCR brahmin](../Scripts/Server/Locations/NCR/quest_ncr_brahmin.fos) schedules a one-minute unsaved NPC event during location creation. Test reloading in that window before assuming NPC placement recovers.
- [Gun Runners](../Scripts/Server/Locations/Boneyard/quest_la_gunr_caravan.fos) saves the release cooldown and resets variables by owner ID. [Junktown power](../Scripts/Server/Locations/Junktown/quest_jt_power.fos) uses a 30-minute repair skill timeout.
- [Boneyard dogs](../Scripts/Server/Locations/Boneyard/quest_la_dogs.fos) has a commented-out respawn registration. Do not count the macro alone as an active deadline.

Only the Brotherhood path was exercised in the [quest clock test](REGRESSION.md#quest-clock). Verify bunker cleanup after multiple reloads before changing its persistence. Enabling persistence alone would leave duplicate events because map initialization runs again.

## Private pause

By default, [Space](CONTROLS.md) toggles manual pause in a named private game with no console or modal screen. During turn-based combat the [existing turn bindings](../Scripts/Client/client_io.fos) retain priority. Esc opens the game menu. Menus, dialogue, dialogue boxes and barter request pause. In Settings, inventory pause defaults off and focus-loss pause defaults on. Both preferences are stored in Client/Pause.ini under Pause as Inventory and FocusLoss. They apply across local worlds. Hosting, joining and the original unscoped server do not negotiate pause.

[Client.cpp](../Source/Client/Client.cpp) combines independent causes each frame. Closing a menu cannot clear a manual pause. The private channel carries the requested state independently from saves and settings. [Server.cpp](../Source/Server/Server.cpp) synchronizes logic workers, freezes GameTick, updates the calendar and acknowledges the transition. The client mirrors that acknowledgement. Pause is transient and is cleared across sessions.

While paused, critter AI, map processing, simulation garbage collection, global time events, the calendar and the main gameplay loop stop. Server movement, global travel commands, crafting, skill use and selected item commands are suppressed. Dialogue choices and inventory management still need to reach the server. A paused world can therefore change through explicit player interaction. Connection maintenance, shutdown, ordinary recovery commits and manual slot saves continue. The automatic slot deadline shifts by the paused duration. Script GetTick remains real time, so scripts measuring elapsed time directly still require individual review.

The isolated [pause test](REGRESSION.md#private-pause) held a 94-second pause, received a ping acknowledgement, saved a manual slot, verified the overlapping menu and manual causes, then observed one delayed event after resume. It also checked independent menu and inventory pauses. The separate -CheckPauseEdges run opened a billboard dialogue. Two manual saves five seconds apart recorded the moving NPC at (70,27). Movement resumed after dismissal. Injected window focus events exercised both settings. Dialogue branches, barter and physical application switching remain untested.

## World speed and waiting

Private local maps run at 1:1 outside pause and Pip-Boy rest. [WorldTime](../Source/Server/WorldTime.h) separates the configured multiplier stored in the save from the effective one sent to clients and exposed to scripts. A private launch starts at 1. Map transfers switch rates before entry callbacks and rebase the clock to avoid rescaling time that already elapsed. Stationary world map play and multiplayer use the saved multiplier (20 in the regression fixture).

Pending calendar deadlines keep their absolute world seconds across map and mode changes. Their remaining wall time can therefore change. During ordinary play REAL_SECOND conversions use the current rate. During explicit calendar advances, [the script clock](../Source/Engine/Shared/WorldClock.h) uses the configured multiplier for new delays, so recurring callbacks retain their previous cadence during long rests. This does not change the calendar rate sent to clients. Private server REAL_MS rounds up at 1:1 because a zero return cancels recurring events. Existing saves keep their format. Network and turn timers use their previous clocks.

Private travel advances the world by [30 game minutes](../Source/Server/WorldTime.h) per completed movement step. At the default 250 ms interval, four uninterrupted steps take two game hours. This is an initial balance value. Terrain, vehicle and character bonuses still affect the distance covered by each step. A final partial step counts as one interval.

[MapManager](../Source/Server/MapManager.cpp) reports actual coordinate changes after the movement script. [ServerClient](../Source/Server/ServerClient.cpp) advances the calendar after movement processing returns and sends the final calendar to the player. During active travel the ordinary calendar rebases to avoid charging elapsed time twice. Stationary groups and encounter prompts use normal time. GameTick, network deadlines and multiplayer keep their existing rates.

[AdvanceWorldTime](../Source/Server/Server.cpp) runs on the single private logic worker. It selects the earliest eligible deadline from global script events and the timer queues of critters present at step start. Global events take priority on ties. After each callback it checks the queues again through the inclusive target. Turn-based critter timers retain their existing deferral rules. A guard stops the advance and logs a warning after 10,000 callbacks. Unused time is discarded in that case.

This advances calendar events only. It does not replay AI frames, map loops or periodic polling. A critter spawned during a callback joins the scan on the next step. Audit content that relies on polling or uses REAL_SECOND for delays that should follow wall time. Check recovery separately before reusing the advance for waiting or sleep.

During private travel the client interpolates the map clock, date and day dial over the movement interval using GameTick. Stopping or waiting shows the authoritative time immediately. The display never drives scripts, events or saves.

Follow the [travel regression](REGRESSION.md#travel-time) to compare travel and local clock samples. In a named private game, click the moving party marker to stop. The server accepts the command from the moving group leader outside encounter prompts. Arrival and manual stop both return the calendar to its ordinary rate.

The route test uses a clean shutdown during travel. Finish the calendar advance for the committed position before writing the exit save, even if shutdown starts during a callback. On reopening, the player chooses a new destination from the saved world coordinates. The pending event retains its original deadline. Test manual slot rollback during travel separately.

## Pip-Boy rest

In a named private game, open the Pip-Boy and click the clock or ALARM. Select a duration or target on the monitor. Esc cancels active rest. Closing the alarm also cancels. The display shows the calendar, HP and elapsed rest time. No separate fatigue meter, bed requirement or sleep screen is planned.

- Offer 10 or 30 minutes and each whole hour from 1 through 6.
- Use the next 06:00, 12:00, 18:00 or 00:00 for morning, noon, evening and midnight. At an exact match, use the next day. Follow the [Fallout 1 clock](https://github.com/alexbatalov/fallout1-ce/blob/main/src/game/pipboy.cc#L1733-L1753).
- Offer rest until the player heals and until the entire party heals. Every three full game hours of rest, each eligible living party member recovers their own Healing Rate in HP, capped at maximum HP. See [Fallout 2 party healing](https://github.com/alexbatalov/fallout2-ce/blob/main/src/party_member.cc#L767-L781). Stop with feedback if the healing target cannot be reached.
- Allow safe local maps and a stationary party on the world map. The server checks for a stationary world map leader, combat, pending encounters, dialogue and enemies recorded on either side of the player enemy stack. Local checks cover the current map. There is no authored location whitelist. Allow Esc to cancel. Interrupt on danger and retain all elapsed time.
- Advance in interruptible steps through calendar deadlines and healing boundaries. Process quest timers, poison and drug effects in order. Verify three consecutive one-hour rests, cancellation before a healing boundary, midnight rollover and interruption by damage.
- Prevent duplicate healing from the player and NPC regeneration paths in [main.fos](../Scripts/Server/main.fos#L2370). Keep hosted and dedicated multiplayer on existing regeneration with no alarm clock time advance. The private player regeneration path retains negative HP changes. Followers use rest healing in private sessions.

[Rest.h](../Source/Server/Rest.h) runs on the private logic worker. It uses steps of at most ten game minutes with a 100 ms minimum interval. Calendar callbacks can interrupt sooner. Each participant carries unfinished three-hour intervals in server AnyData under `rest.seconds.<id>`. A companion must be alive and on the same map or in the same travelling group. A change in party composition or ordinary HP loss interrupts rest. Rest itself is transient.

For each poisoned participant, refuse or interrupt private rest at HP <= 5 + predicted next damage. [PoisonDamage](../Source/Server/Rest.h) mirrors [cte_Poison](../Scripts/Server/poison.fos). Subtract two poison levels, clamp at zero, divide by three with integer truncation and add one. Recheck after each timer. Only accept an HP loss from that participant's poison timer when the level and damage both match. A final tick that clears poison leaves no pending damage. Safe ticks preserve rest credit and three-hour healing. This rule does not pause poison outside rest or alter multiplayer.

[Rest options](../Source/Engine/Shared/RestOptions.h) are shared between the client and server. The private channel uses the sandbox-v2 mapping. Rebuild both executables and stage matching scripts together. See the [rest regression](REGRESSION.md#pip-boy-rest).

## Verified restart and rollback

The isolated -CheckManualSave -CheckClock run passed all seven logins with two characters and a multiplier of 20. The manual slot recorded second 722940. The later exit commit recorded 722957. After eight seconds offline, the next start hook reported 722957. Restoring the manual slot and waiting again produced 722940 at startup. The saved event deadline remained 728884 in both runs. After checking that deadline, the fixture shortened the delay to one world second. The callback fired once per timeline.

These values are observations from one run. The test compares each generation dynamically. It covers a stopped server, character switches and rollback. The separate pause test covers in-session suspension. Natural five-minute expiration remains untested.

## Reproduction

Follow [world continuity](REGRESSION.md#world-continuity) with -CheckManualSave -CheckClock. The staged script samples start and world_save. Compare the startup clock to the selected generation, including the manual slot before the later exit commit. No test hooks are installed in the game package.
