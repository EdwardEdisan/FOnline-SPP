# Combat audit

Stage 4.1 of the [session plan](SINGLE-PLAYER.md). Static review of the working tree based on `9261be4`, including the uncommitted native menu and [sandbox preview](SANDBOX-SETTINGS.md). No combat encounter was run for this review. Source references below are relative to the repository root. Player installations and generated packages were excluded.

## Stage 4.2 implementation

The audit tables below describe the original baseline. [WorldCombat.h](../Source/Engine/Shared/WorldCombat.h) now holds the mode for the server process. MainServer loads the named world choice before script startup. The original layout and missing files default to turns. The server exposes read-only `__WorldCombatMode` to AngelScript. Player login, group matchmaking, encounter prompts and the quest sites that formerly consulted player preference now use this policy. GM_GlobalInvite accepts only the group. A positive or zero client answer accepts an encounter without selecting its mode. Negative answers still decline.

The existing generated-location guard preserves combat already in progress. Stage 4.4 adds a persistent opt-in tag in MapData.Reserved[0] for new eligible encounters and quest maps. These maps follow the world mode between fights. Existing unmarked maps retain their availability. Manual availability overrides clear the tag. Administrator overrides remain separate. The client command `~combatmode` reports the world setting. Existing local configuration files are left alone.

[TestWorldCombat.ps1](../tests/TestWorldCombat.ps1) exercises the script startup callback on the original layout, a named world without a file, its real-time restart and a fresh default world. It does not simulate attacks, reconnects or group invitations. The deadline table below records the pre-change behavior.

## Stage 4.3 implementation

[TurnClock.h](../Source/Engine/Shared/TurnClock.h) uses unsigned elapsed time. A turn snapshots its duration when the map selects the actor. Until explicit hosting exists, --LocalSession denotes solo and standalone servers use the multiplayer setting. Zero configured seconds selects unlimited. The NPC limit still comes from GameOpt.TurnBasedTick. The one-second transition is independent.

The existing OTHER_YOU_TURN field carries milliseconds, all bits set for unlimited, or zero for closed. Use matching client and server builds. Map::GetCritterTurnTime returns the current remainder for rejoining actors and observers. Client input and the script HUD read the same clock. Unlimited turns keep their label without digits. A disconnected unlimited player yields the turn immediately. A timed disconnect does not renew the deadline. Offline players retain the script skip at turn entry.

On the working tree based on 9261be4, the isolated AsterVale fixture with three configured seconds retained solo input after 32 seconds and accepted manual end. A standalone server using the same staged fixture reported 4.016 seconds between actor callbacks including the transition. Both probes forced combat from a disposable script. These checks do not cover natural encounter generation, a second client reconnecting in play, or visual HUD inspection.

## Stage 4.5 two-client regression

Working tree based on `bfc3f4e`. [TestDuoTurn.ps1](../tests/TestDuoTurn.ps1) stages a server, two clients and a copy of the disposable AsterVale and BirchHill save. Use the [session fixture](SESSION-AUDIT.md) with local-map player IDs 1 and 2. Run after Build.bat Release. Supply only disposable credentials shared by the two test accounts.

```powershell
$duo = @{
    FixtureSave = 'build/duo/Server/save'
    FirstName = 'AsterVale'
    SecondName = 'BirchHill'
    TestPassword = $env:SPP_TEST_PASSWORD
}
.\tests\TestDuoTurn.ps1 @duo
.\tests\TestDuoTurn.ps1 @duo -Unlimited
.\tests\TestDuoTurn.ps1 @duo -Unlimited -NpcAttack
```

| Scenario | Observed result |
| --- | --- |
| 20 seconds, reconnect | Two runs resumed with 14,481 and 14,110 ms. The observer saw the opening actor and received a fresh 20,000 ms turn. |
| Unlimited, disconnect | The next player took control without waiting for a deadline. Both received the unlimited marker. |
| NPC attack | The probe spawned a dog (prototype 82) and scheduled its attack. The normal NPC attack path started turns. Both players received turns and the server recorded NPC turn entry and exit. |
| HUD at 1024 x 768 | The timed capture showed Your turn 14. The unlimited branch originally rendered a literal VALUE. After removing the placeholder from the localized string, the capture showed Your turn alone. |

The default and unlimited probes force turn entry on a disposable map. The NPC probe supplies the attack plan. Screenshots stay under the staged client directories. Review the turn tab separately from camera position. These tests do not cover natural world-map encounter generation, companions or a save restored mid-fight.

## Stage 4.5 field verification

[TestFieldCombat.ps1](../tests/TestFieldCombat.ps1) uses a disposable save with player ID 1 on a local map. Run from the repository root after a Release build with two unused ports. Use only disposable credentials. The test creates new installations under build. [FieldCombat.fos](../tests/FieldCombat.fos) runs only in their staged main modules.

```powershell
$field = @{
    FixtureSave = 'build/duo/Server/save'
    TestName = 'AsterVale'
    TestPassword = $env:SPP_TEST_PASSWORD
}
.\tests\TestFieldCombat.ps1 @field
.\tests\TestFieldCombat.ps1 @field -Travel -Port 36609
```

- **Travel.** The probe transfers the actor to the world map. The client sends a movement command, accepts an encounter if prompted and ends its first turn. Normal encounter selection and spawning are left intact. The observed route left map 204, entered a generated turn-enabled map 208 and reached a player turn. The route is stochastic. A non-hostile encounter can require a repeat.
- **Companion.** The fixture creates an ally using MakeFollower with FOLLOWER_TYPE_COMPANION and schedules a dog attack. The ally received and completed an AI turn. This verifies participation and owner linkage. Recruitment dialogue and long-term loyalty are outside the probe.
- **Save and restart.** The final server save recorded active combat, map 204, follower 5004145, 187 HP and 10 AP. A restart retained the map, eligibility, follower and owner link. Replaying a copy of the previous generation recorded 187 HP during player initialization and a later +4 heal in critter_idle. Comparing only post-login samples would have mistaken regeneration for a load discrepancy.
- **V1 baseline.** MapData did not include the runtime turn queue. An old world can still be loaded but cannot recover a turn that was never recorded.

### V2 combat snapshots

[MapManager.cpp](../Source/Server/MapManager.cpp) writes the active map count after the script functions and before the trailing version. Each record contains ten 32-bit words (map ID, participant count, cursor, round, turn, total turns, start second, transition flag, pending end flag and remaining milliseconds), followed by ordered critter IDs. The cursor selects the actor. AP and movement points stay in the existing player and NPC records. Use the matching server and scripts. Older servers cannot load V2 files.

The first client to enter play on a restored map with player IDs restarts its turn clock. Until then the map preserves the interval even if saved again. NPC-only queues resume during loading. No new round or turn-start callbacks run on restoration. The ordinary offline and turn-expiry rules apply after resumption. This does not pause other world timers.

Run TestFieldCombat.ps1 twice with the fixture above, first with the default unlimited timer and then with -TurnSeconds 90. Both runs on the ea7e2f8 working tree restored the player, the three ordered actor IDs, 4 AP, follower ownership, counters and remaining time. The client ended the restored turn and the companion started and ended its turn. The initial regression caught real-time AP regeneration on entry because the map script shortened the turn-based battle timeout. The script now preserves the sentinel and keeps returning participants' AP on encounter maps.

Still to exercise directly are NPC actions in progress, the between-turn timeout, deleted participants and multiple players joining a restored fight in different orders.

## Decisions for implementation

Keep the map turn engine and the existing initiative calculation. Resolve world policy on the server before selecting or creating an encounter. Preserve the active fight's mode until it ends. Capture the player time limit separately at each turn start. A zero setting means unlimited in the editor, but the existing wire and client behavior would expire such a turn immediately.

## Mode selection

| Consumer | Evidence in the working tree | Action |
| --- | --- | --- |
| Named world startup | Source/Server/MainServer.cpp, SelectWorld validates sandbox.cfg into a local Rules object. Source/Engine/Shared/SandboxSettings.h defaults to turns and zero seconds. The object goes out of scope. | Retain accepted rules for the loaded world. Define equivalent defaults for the original save path and older worlds. |
| Client preferences | Source/Engine/Core/ConfigFile.cpp:200 reads DefaultCombatMode. Scripts/Client/client_main.fos:938 loads a script preference. Scripts/Client/client_messages.fos:874-880 changes it and sends a request. Source/Client/ClientNetSend.cpp:62 sends the mode at login. | Keep these inputs from overriding a world rule. Explain the effective mode in the UI. |
| Player state | Source/Server/ServerClient.cpp:2180,2343 copies the mode on session replacement and login. Scripts/Server/main.fos:1896 converts ANY to real time. Scripts/Server/unsafe_client.fos:1670-1674 can update it again. | Resolve policy in one server function. Changing the client default alone leaves competing writers. |
| Encounter matching | Source/Server/MapManager.cpp:1006,1188 passes a group mode to GM_GlobalInvite. Scripts/Server/worldmap.fos:1265-1316 filters existing encounters by group leader preference. Lines 2192-2242 branch on caravan and encounter state. | Use the same resolved mode for matching and generation. Preserve existing encounter restrictions. |
| Encounter creation | Scripts/Server/worldmap.fos:2524-2528 sets availability on each map and marks the encounter turn-based only for a new turn-based encounter. | Preserve an existing encounter's mode when another group joins. Test explicit real time separately. |
| Quest locations | Scripts/Server/utils.fos:1463 enables all maps in a location. Callers include Quests/Scenarios/quest_antlair.fos:28, quest_tanker.fos:47 and Locations/Junktown/quest_jt_scorpion.fos:46 under Scripts/Server. Scripts/Server/cheats.fos:5413 has a separate override. | Review each caller before replacing player preferences. Keep scripted restrictions and administrative overrides explicit. |
| Attack entry | Source/Server/Map.cpp:79 initializes availability to false. Source/Server/ServerScriptMap.cpp:170-204 exposes availability, active state, start and deferred end separately. Scripts/Server/Combat/combat.fos:478 starts turns on an eligible inactive map. | Keep eligibility separate from active combat. Avoid globally enabling all town and quest maps. |

## Round and turn lifecycle

| Consumer | Evidence | Action |
| --- | --- | --- |
| Map setup | Source/Server/Map.cpp:1985-2038 initializes counters and battle timeouts, adjusts AP and calls begin hooks. GenerateSequence at 2234 passes map critters and the initiator to script and filters the result by current map. | Test the opening attack separately from the first scheduled turn. |
| Initiative | Scripts/Server/main.fos:4095-4163 excludes dead actors and sorts descending by sequence, agility and luck. A random bit chooses the direction of ID ordering for equal stats. The special first-attacker insertion is commented out. | Preserve this ordering. The attacker has no guaranteed first slot from that script. |
| AP and movement | Source/Server/Map.cpp:2115-2225 clears positive AP at turn end, refills from action points scaled by AP_DIVIDER, carries negative AP debt and handles knockout. Source/Server/ServerClient.cpp:348-377 spends movement AP before normal AP and ends an exhausted turn. | Verify movement-only AP, debt, knockouts, death and manual end independently of the timer. |
| NPC and follower AI | Source/Server/ServerNpc.cpp:17-58 gates AI by turn and can end it early. Scripts/Server/main_planes.fos:546,1292,1406 consult availability for AI decisions. No direct turn override was found in Scripts/Server/NPC/follower.fos. | Keep NPC deadlines finite. Test a companion with and without a target and verify control returns to the player. Follower behavior remains unverified in play. |
| Round exit | Scripts/Server/main.fos:3992-4021 checks later rounds. With at least two IDs, one valid living participant can keep combat running. NPCs need an attack plane. Players need positive HP and no end-combat flag. Otherwise the script requests termination. | Test the last hostile dying, neutral bystanders and a player requesting end combat. Ending a turn and ending combat are distinct. |
| World events | Source/Server/ServerClient.cpp:68 gates scheduled critter events during turns. Source/Server/Map.cpp:2039-2068 clears battle state, sends game info and calls ContinueTimeEvents with elapsed game seconds. | Verify delayed events after a long turn. Keep world clock and quest timer changes separate. |

## Deadline and synchronization

| Consumer | Evidence | Action |
| --- | --- | --- |
| Server clock | Source/Engine/Shared/GameOptions.cpp:43 and Scripts/Shared/config.fos:31 set 30000 ms. Source/Server/Map.cpp:2211-2213 uses that duration for the actor, observers and the server deadline. | Resolve by actor and session type. Solo players always have unlimited time. Hosted players use the saved duration or unlimited. Preserve the multiplayer setting in solo. |
| Turn progression | Source/Server/Map.cpp:2071-2113 checks missing actors, death, AP and HP, then alternates between turn and transition. EndCritterTurn sets the deadline to now. Source/Engine/Shared/Defines.h:163 sets a separate 1000 ms transition. | Model unlimited explicitly. Skip only automatic player expiration. Keep manual and forced completion and the transition delay. Use elapsed-time comparisons safe across tick wrap. |
| Disconnect and rejoin | Scripts/Server/main.fos:4073 ends an offline player's turn at turn entry. Source/Server/ServerClient.cpp:2509-2517 sends remaining time to the returning actor or observer. | Test disconnect during an already unlimited turn. Define a server fallback to prevent blocking other players. Resend the original turn state without renewing its deadline. |
| Client action gate | Source/Client/ClientNetCritters.cpp:524,717 adds the received value to GameTick. Source/Client/ClientCritters.cpp:50 requires a future deadline, matching actor and positive AP. | Update both receive paths and the action gate together. Distinguish unlimited, expired and transition states. |
| HUD | Source/Client/ClientScriptGraphics.cpp:62-65 exposes remaining milliseconds. Scripts/Client/chosen_tabs.fos:219 draws the number in seconds. | Keep the turn indicator and omit the number for unlimited turns. Hiding the number alone leaves the input gate unchanged. |

## Verification plan

1. Use isolated installations. Compare a legacy world without sandbox.cfg, a new default world and a world explicitly set to real time. Try a random encounter and a quest location with conflicting client preferences.
2. Record actor IDs, initiative, AP, round and transition on the server. Wait beyond 30 seconds in solo, act, then end the turn. Repeat with AP exhaustion, knockout and a companion.
3. With two clients compare finite and unlimited turns. Check observer UI, late join, disconnection mid-turn and reconnect. A changed duration should apply on the next turn and a changed mode on the next fight.
4. End combat and verify exploration, pending critter events and restart behavior. Check whether the map's availability and active round survive separately before promising mid-combat saves.

Reproduce the source inventory with `rg -n 'MODE_DEFAULT_COMBAT|SetTurnBasedAvailability|BeginTurnBased' Scripts/Server Source/Server` and `rg -n 'TurnBasedTick|OTHER_YOU_TURN|GetCritterTurnTime|GetTurnBasedTime|TurnBasedTime' Source Scripts`. These searches locate consumers. They do not exercise runtime callbacks.
