# Single player and multiplayer implementation plan

Status — proposed. Baseline — `51af2d6`. No runtime changes are included.

Start with [architecture](ARCHITECTURE.md), [build and recovery](../BUILD-x64.md) and the [regression matrix](REGRESSION.md). The current local game already uses separate client and server processes. The server owns world and character persistence. Keep that boundary for both modes.

## Design decisions

- **Turn-based combat is the default for single player and multiplayer, including cooperative play.** Use it as the baseline for encounter design, AI, action points, balance and combat UI. Real-time combat requires an explicit choice or rule. This decision applies to combat only.
- **Player turns have no time limit in single player.** In multiplayer, including cooperative play, the host or server administrator can set a turn duration or disable the limit. The server enforces the rule. Show a countdown only when a limit applies. Keep AI turns and other gameplay timers independent.

- Offer **Single Player** and **Multiplayer** in one client. Cooperative play uses multiplayer rules. Keep one engine, server, script set and content tree.
- Separate how players connect from how the world works. A local game starts a private server automatically. Multiplayer supports hosting and joining a dedicated or player-hosted server.
- Keep account, roster and character lifecycle design in the separate [character notes](CHARACTERS.md). Session work only needs the world continuity guarantees below.
- **The world is the unit of saving and loading.** Each slot holds one consistent snapshot of the world and its entire roster. Even in single player, several characters can take turns in the same evolving world. Switching characters never loads a different snapshot.
- **Hard mode supports permanent character death.** The world survives the death of any character, including the last playable one.
- **Time controls and gameplay timers are required.** Keep the world clock and pending events independent of the controlled character.

## Target player flows

| Entry | Flow |
| --- | --- |
| Continue | Resume the last valid local world |
| Single Player | Start a new world or load an existing world privately |
| Multiplayer | Host a world or join a server under its access rules |
| Change character | Keep the same world running without rewinding it |
| Permanent death | Keep the world available even when no playable characters remain |
| Open to friends | Explicitly enable hosting for a local world, then return to private play with guest progress preserved |

## Implementation order

The [one-window and single-executable plan](SINGLE-EXECUTABLE.md) tracks the native menu, client and server separation, and eventual in-process hosting. Preserve these boundaries while implementing session features.

Complete each phase in an isolated installation. Record the revision, changed paths, test evidence and remaining decisions in the [handoff](REFACTORING.md) as work progresses.

### 1. Establish the baseline

- [x] Trace startup, login, registration, reconnect and shutdown from [client startup](../Source/Client/MainClient.cpp) and [client screens](../Scripts/Client/client_gui.fos) through [server startup](../Source/Server/MainServer.cpp) and [client handling](../Source/Server/ServerClient.cpp).
- [x] Map account names, character IDs, ownership references, privileges, world files, character files and backup generations.
- [ ] Before account migration, review all gameplay scripts that assume one login equals one character. Track this separately from world storage.
- [x] Reproduce a local session and a two-client session. Save, restart and compare a known inventory item, quest state and world change. Record any existing failures before changing code.

**Exit when** the handoff contains a lifecycle diagram, persistence inventory, test fixtures and a decision on importing existing saves and accounts.

### 2. Define world and session boundaries

- [ ] Map stable world identity, save generation, session ownership and current control separately. Keep credentials and access rights outside gameplay snapshots.
- [ ] Define how the server releases and resumes control without replacing the world. Use test fixtures for multiple characters while roster design is pending.

**Exit when** the same world can be identified across disconnect, restart and changes of control, including periods without an active character.

### 3. Add session management and rules

- [ ] Implement [Sandbox Settings](SANDBOX-SETTINGS.md) for each world. Reuse the editor during creation, from world selection, from Esc during play and in multiplayer administration. Start with combat mode and the player turn limit.

- [x] Align the [client template](../Config/Client/Engine.cfg), saved client preference and [server fallback](../Scripts/Server/main.fos) with the turn-based default. Preserve explicit choices. Check [encounter selection](../Scripts/Server/worldmap.fos) and map-specific overrides.
- [ ] With fresh settings, verify that solo and two-player encounters start in turns. Check initiative, action points, end of turn, AI turns and return to exploration. Verify reconnect and an explicit real-time choice separately.
- [ ] Trace [__TurnBasedTick](../Scripts/Shared/config.fos) and its consumers. Wait beyond 30 seconds in a solo turn with action points remaining and verify control stays with the player. Test manual turn completion, timed and unlimited multiplayer turns, and reconnect without resetting a running deadline.

- [x] Add local world creation and selection, automatic startup, readiness checks and graceful shutdown. Only stop a server started by this session.
- [ ] Add the multiplayer menu path and local profile selection. Coordinate with character design.
- [ ] Preserve dedicated server startup and remote login. Add hosting and direct connection. Defer server discovery and favorites.
- [ ] Make the server enforce player limits, access, PvP, friendly fire, shared XP, quest sharing, pause and save permissions. Expose available actions to the client. Preserve existing multiplayer defaults until reviewed.
- [x] Test local startup failure, an occupied port, a simulated client failure and normal exit.
- [ ] Verify private play rejects remote connections and leaving a remote server keeps it running.

**Exit when** the same build supports private play, hosting and joining without manual configuration changes between sessions.

### 4. Implement world saves and simulation controls

#### World snapshots

- [ ] Isolate campaigns. Save active, inactive and dead characters, faction memberships, NPCs, vehicles, containers, companions, quests, world clock and pending gameplay timers in the same generation. Restore only complete generations.
- [ ] Add named world slots, rotating autosaves on location transitions and at configurable intervals, quicksave (F5), quickload (F9) and Continue. Preserve the last good generation after interrupted writes. Review [world recovery tests](../tests/TestWorldRecoveryX64.ps1) before extending coverage.
- [ ] Test solo play with two characters. Have A put an item in a shared container. Switch to B, take the item and save. Reload the world and verify the item exists only in B's inventory. Switch back to A and verify the container stays empty and A retains personal progress.
- [ ] Define who may restore a shared world and how connected players are informed and disconnected before rollback. Keep shared rollback disabled until tested.

#### Hard mode

- [ ] Preserve world changes, other characters and pending events after permanent death. Verify the world can be saved and reopened with no survivors. Coordinate rollback behavior with the character design before enabling hard mode restores.

#### World clock and timers

- [ ] Inventory combat, AI, travel, quest, cooldown and scheduled event timers. Document which follow simulation time and which require real time. Review long real-time gameplay delays for conversion to world time. Keep network and connection maintenance responsive during pauses.
- [ ] Add manual pause (Space), menu pause (Esc), dialogue pause and configurable inventory and focus-loss pauses for solo play. Apply multiplayer pause and time controls only with server permission under the selected host or voting policy.
- [ ] Support accelerated world map travel, waiting until a chosen hour or morning, rest and sleep. Advance affected timers consistently and process scheduled events in order.
- [ ] Test a pending event across pause, character switch, save, restart and accelerated travel. Verify it fires once at the expected world time. Check combat and AI freeze and resume correctly, and switching characters never resets the world clock.

**Exit when** restoring a slot reproduces known world and character values together, leaves other campaigns untouched and recovers safely from an incomplete save.

### 5. Open an existing world to friends

- [ ] Back up a solo campaign, explicitly enable hosting and associate guest characters with their owners. Start with a controlled restart if necessary.
- [ ] Define guest absence, shared quest rewards and rollback behavior for guests created after the selected save. Keep unrelated server characters separate.
- [ ] Test solo play, guest join, guest departure, private restart and later guest return. Verify progress, ownership and access at each transition.

**Exit when** the host can continue alone and reopen the same world without losing guest progress during normal mode changes.

### 6. Review gameplay and usability

- [ ] Audit real-time delays, group encounters, trading, clans and territory control in both modes before changing balance.
- [ ] Prioritize configurable difficulty, companion commands, quest tracking, inventory tools and map markers. Evaluate cooperative, PvE and PvP presets using the same rules.
- [ ] Evaluate faction simulation, caravan activity and dynamic events separately after measuring performance and save impact.

## Decisions to revisit

| Before | Decision |
| --- | --- |
| Persistence design | Existing save import, world identity and slot retention |
| Shared sessions | Host permissions, guest identity, quest ownership and pause policy |
| Save restoration | Guest roster conflicts, backup retention and rollback permissions |
| Hard mode | Death commit timing, availability of older world slots and recovery after interrupted writes |

**Implemented** — [local world menu and lifecycle](ARCHITECTURE.md#local-session-lifecycle), [independent world roots](ARCHITECTURE.md#independent-worlds--storage-boundary) and [two-client switching tests](SESSION-AUDIT.md#named-world-follow-up). Named worlds support [recoverable deletion](../BUILD-x64.md#play-from-the-local-world-menu) with confirmation and an exclusive server lock. Press Esc at login or use the in-game Exit button to return to the native menu and switch worlds.

**Implementation order** — native main menu, C++ session management, [Sandbox Settings](SANDBOX-SETTINGS.md), turn-based combat and turn limits, multiplayer, save management, then game time. The native local flow runs in C++ with SessionManager.exe retained for comparison.

The [combat audit](COMBAT-AUDIT.md) traces mode selection, initiative, deadlines and reconnect behavior. Gameplay validation remains open.

**Next task** — exercise natural combat, HUD behavior, companions and two-client sessions. Player turn limits now use the shared clock. Verify two-client reconnection and HUD presentation in play. New eligible encounters now use the world mode. Esc opens Sandbox in native named local sessions. The server applies validated settings between turns and fights on eligible maps. Older unmarked maps keep their availability. Multiplayer editing requires a separate permissions and synchronization path. Preserve the private default. Complete the remaining identity and privilege review before migrating accounts.
