# Single player and multiplayer implementation plan

Status — proposed. Baseline — `51af2d6`. No runtime changes are included.

Start with [architecture](ARCHITECTURE.md), [build and recovery](../BUILD-x64.md) and the [regression matrix](REGRESSION.md). The current local game already uses separate client and server processes. The server owns world and character persistence. Keep that boundary for both modes.

## Design decisions

- **Turn-based combat is the default for single player and multiplayer, including cooperative play.** Use it as the baseline for encounter design, AI, action points, balance and combat UI. Real-time combat requires an explicit choice or rule. This decision applies to combat only.
- **Player turns have no time limit in single player.** In multiplayer, including cooperative play, the host or server administrator can set a turn duration or disable the limit. The server enforces the rule. Show a countdown only when a limit applies. Keep AI turns and other gameplay timers independent.

- Offer **Single Player** and **Multiplayer** in one client. Cooperative play uses multiplayer rules. Keep one engine, server, script set and content tree.
- Separate how players connect from how the world works. A local game starts a private server automatically. Multiplayer supports hosting and joining a dedicated or player-hosted server.
- Develop the [character and account system](#characters-and-accounts) as part of stage 6. Earlier session work must preserve the world continuity guarantees below.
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

#### Multiplayer host and join

The [native menu](../Source/Client/WorldMenu.cpp) supports direct join and hosting a named world for one guest IPv4 address. The [game listener](../Source/Server/Server.cpp) defaults to loopback for private and standalone launches.

| Entry | Player action | Exit |
| --- | --- | --- |
| Continue, New Game, Load Game | Play privately, including after hosting | Stop the owned server and wait for its save |
| Multiplayer / Join Server | Enter host name or IPv4 address and port, then use the existing login for a dedicated or player-hosted server | Disconnect this client only and return to Multiplayer |
| Multiplayer / Host World | Choose a named world, enter the guest LAN IPv4 address, review the port and confirm | Leaving ends the session for everyone and saves the world |
| Back | Cancel before launch or connection | Restore the previous screen without changing access |

Initially create worlds through New Game and reopen them for hosting after a clean shutdown. Preserve the same world ID, timeline, characters and Sandbox settings. Require fresh confirmation for every hosted session. Keep access out of world rules and Continue history. Defer live switching, discovery, favorites and character selection.

**Hosting a world on a trusted LAN**

1. Open Multiplayer and choose Host World (F2). Use Up and Down or the arrows to select a named world. Create one through New Game first if needed.
2. Enter the **guest computer's** private IPv4 address. Select Review, check the world, guest and configured port, then select Host. Back cancels review. Do not forward the port to the Internet.
3. On the guest computer, join using the **host computer's** LAN IPv4 address and the displayed port. Sign in through the existing login screen. The host uses loopback.
4. Select Exit or close the host window. Choose Stay (Esc) to continue or End session (Y) to confirm. The prompt leaves the world running. After confirmation the server refuses new connections, sends a game message to connected players and waits five seconds before shutdown. Wait for saving to finish. Play or Continue opens the same world privately. Host World requires a fresh address and confirmation every time.

The owned server binds all IPv4 interfaces during hosting. [SessionAccess.h](../Source/Engine/Shared/SessionAccess.h) accepts only 127.0.0.1 and the selected RFC 1918 source address before game processing. This is an address filter. Multiple users sharing that address can reach login. It does not identify a person or replace login. DEV_VERSION builds reject hosting. Hosted worlds use the saved multiplayer turn limit. Live Sandbox editing remains private. Dedicated LAN opt-in remains pending. Forced termination of the host process bypasses the confirmation and grace period.

**Using Join Server**

Select Multiplayer, type a host name (up to 128 ASCII characters) or IPv4 address and use Tab or click to edit the port (default 4000). Press Enter or click Join. Use only trusted, compatible servers. The first connection downloads the server cache. Use the normal login screen to sign in or retry. Esc at login or Exit in the game returns to the address form. Esc there returns home.

The menu hides while a second instance of the same executable runs the guest client. The guest receives the endpoint without local login arguments and uses a separate join-prefixed cache per host and port. The original process retains local settings and its world list. This is an interim two-process implementation.

[TestJoin.ps1](../tests/TestJoin.ps1) verified refusal, retry, authenticated guest exit with a second player still connected and private login in the original client on another port. These tests use independent copies of a fixture on loopback. They do not establish LAN access or progress across hosting transitions.

**Implementation order**

1. **Join Server.** Validate the address and decimal port (1 through 65535). Reject path characters. [MainClient.cpp](../Source/Client/MainClient.cpp) overrides the local endpoint and [Client.cpp](../Source/Client/Client.cpp) selects a cache during initialization. Select the destination before cache and script initialization or reinitialize both on transition. Isolate remote caches and credentials. Never submit local credentials automatically. Restore local endpoint, proxy and cache on return without rewriting configuration.
2. **Ownership.** Separate private, hosted and joined sessions from native menu availability. Check ownership on both menu and application exit. Joining must never start or stop a [local server](../Source/Client/LocalSession.cpp), lock a world or enable local Sandbox editing. Clear pending connections on refusal, timeout, cancellation or disconnect and offer retry or Back.
3. **Host World.** Separate process ownership from solo combat in [MainServer.cpp](../Source/Server/MainServer.cpp). Reuse the owner handle, readiness signal, world lock and shutdown handshake. Apply multiplayer turn settings. Keep private and default standalone binds on loopback. Require explicit server-side admission and privilege checks before enabling network access. Abort startup on invalid access settings or bind failure. Let dedicated administrators opt in independently.
4. **Acceptance tests.** On disposable copies, leave a dedicated server with a second client still playing. Check failed login, cancellation and returning to a local world with its original endpoint and cache. Exercise occupied ports and owner exit during startup. Using isolated clients on one PC, verify private rejection, hosting, guest arrival and departure, host shutdown with a guest online, private rejection after restart and guest progress after reopening. Compare a shared container and pending event across restarts.

### 4. Implement world saves and simulation controls

#### World snapshots

- [x] Restore [active combat](COMBAT-AUDIT.md#stage-45-field-verification) with the world. Include the participant order, current actor, AP, round, transition state and remaining duration including unlimited turns. Preserve legacy save loading.
- [ ] Isolate campaigns. Save active, inactive and dead characters, faction memberships, NPCs, vehicles, containers, companions, quests, world clock and pending gameplay timers in the same generation. Restore only complete generations.
- [x] Offline named slots for a stopped private world. See [commands and coverage](REGRESSION.md#offline-world-slots).
- [x] Manual snapshots from Esc > Sandbox > Save world in named private sessions. Each request creates a separate UTC-stamped slot.
- [x] Select a slot in a named private game, confirm rollback, stop the server, restore offline and reconnect.
- [x] Keep Shift+F5 (message panel) and Shift+F9 (player awareness) consistent in private and multiplayer sessions. Reserve F5 and F9 for private saves and loads.
- [x] Expose [gameplay key rebinding](CONTROLS.md) in Settings with shared defaults, conflict confirmation and reset.
- [x] F5 creates a separate timestamped quicksave. F9 offers the most recent quicksave for confirmation.
- [x] Edit autosave timing, location triggers and retention from Sandbox during creation, before launch and in a private session.
- [x] [Rotating automatic and quick slots](REGRESSION.md#automatic-slots-and-retention) with per-world limits, timed saves and location changes.
- [x] [Slot browser](REGRESSION.md#slot-browser) with local timestamps, custom manual titles, confirmed overwrite and archive, and loading from the main menu.
- [x] [Continue](REGRESSION.md#continue-selection) ranks the highest numbered save per world and skips interrupted publications and invalid headers. The server validates the complete save on startup. Review [world recovery tests](../tests/TestWorldRecoveryX64.ps1) before extending coverage.
- [x] Test solo play with two characters. Have A put an item in a shared container. Switch to B, take the item and save. Reload the world and verify the item exists only in B's inventory. Switch back to A and verify the container stays empty and A retains personal progress.
- [x] Verify [guest progress after private play](REGRESSION.md#world-continuity) with the same saved container, personal quest variables and a pending world event.
- [ ] Define who may restore a shared world and how connected players are informed and disconnected before rollback. Keep shared rollback disabled until tested.

#### Hard mode

- [ ] Preserve world changes, other characters and pending events after permanent death. Verify the world can be saved and reopened with no survivors. Coordinate rollback behavior with the character design before enabling hard mode restores.

#### World clock and timers

- [x] [Inventory clock consumers and review representative long gameplay delays](WORLD-TIME.md). Track combat, AI, travel, quests, cooldowns, scheduled events and real-time connection maintenance.
- [x] [Audit representative quest deadlines and startup reconstruction](WORLD-TIME.md#quest-deadline-audit). Verify the Brotherhood cooldown across pause, save, restart and movement.
- [ ] Reproduce military base cleanup and NCR brahmin NPC placement across reloads. Verify tanker cooldown expiry with an absent owner before changing content balance.
- [x] [Private pause](WORLD-TIME.md#private-pause) on Space outside turn-based combat, Esc menus and dialogue, with optional inventory and focus-loss triggers.
- [x] Verify live dialogue, focus changes and NPC movement in private play.
- [ ] Apply multiplayer time controls only with server permission under the selected host or voting policy.
- [x] Run the private local calendar at one game second per real second outside pause and rest. Preserve the configured world rate for multiplayer and stationary world map play.
- [x] Advance game time faster during single-player world map movement than on local maps. Use one fixed travel rate without manual speed controls. Preserve multiplayer timing.
- [x] Verify arrival, client stop, exit save during travel and recovery of position, calendar and a pending event after restart.
- [x] Implement one [Pip-Boy alarm clock](WORLD-TIME.md#pip-boy-rest) for private rest on local maps and while stationary on the world map. Use 06:00, 12:00, 18:00 and 00:00 as the four daily targets.
- [x] Apply classic Healing Rate every three hours of rest to the player and companions. Preserve multiplayer regeneration and prevent double healing.
- [x] Exercise Esc, timed damage, companion healing, midnight, morning, moving party rejection and hosted regeneration.
- [x] [Verify combat and hostile NPC rejection, dynamic poison thresholds, Mentats expiry and partial rest after reload](REGRESSION.md#pip-boy-rest).
- [x] [Verify travel poison and Mentats, companion poison interruption and combat AI pause and resume](REGRESSION.md#private-travel-effects-and-combat-pause).
- [ ] With the phase 6 roster, switch characters while a timer is pending. Verify the clock survives the switch and the event fires once across pause, save, restart and travel.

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

#### Characters and accounts

- [ ] Allow one account to own multiple characters in the selected world. Let the player switch characters without signing in again. Verify ownership on the server when switching or reconnecting.
- [ ] Group characters by faction, listing unaffiliated characters separately. Use a flat list when nobody belongs to a faction. Omit how long each character has existed in the world from the selection screen.
- [ ] Verify that switching characters in single player preserves the current world, clock and pending events. Keep each character's inventory, skills, reputation and personal quests distinct.
- [ ] Define character creation, deletion, respawn and permanent death using the [character notes](CHARACTERS.md). Coordinate the last survivor and rollback cases with [hard mode](#hard-mode).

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

**Next task** — review phase 5 host access and ownership across private and hosted play. Keep manual slot rollback during travel and mouse hit testing in regression coverage. The [pause regression](REGRESSION.md#private-pause) covers dialogue, simulated focus changes and NPC movement. Keep shared rollback disabled. Physical two-machine testing is skipped. [Field tests](COMBAT-AUDIT.md#stage-45-field-verification) verified travel encounters and companion turns. V2 saves restore the active player turn across restart. Verify saves during NPC actions and between turns separately. [Two-client tests](COMBAT-AUDIT.md#stage-45-two-client-regression) covered reconnect, unlimited handoff, HUD labels and NPC attack turns. New eligible encounters now use the world mode. Esc opens Sandbox in native named local sessions. The server applies validated settings between turns and fights on eligible maps. Older unmarked maps keep their availability. Multiplayer editing requires a separate permissions and synchronization path. Preserve the private default. Complete the remaining identity and privilege review before migrating accounts.
