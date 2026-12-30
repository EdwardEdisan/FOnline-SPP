# Sandbox Settings

Design direction recorded at `9261be4`. The native menu supports named worlds. During local play, open Esc, choose Sandbox, then Apply. Back or Esc discards unapplied changes and returns to the pause menu. Simulation continues during editing. Press F2 or click Sandbox during creation or from the world list. Click the combat mode or press Space to toggle it. Type seconds directly and use Backspace to edit. Apply accepts a creation draft or updates an existing world. Defaults resets the draft. Cancel or Esc discards changes.

[SandboxSettings.h](../Source/Engine/Shared/SandboxSettings.h) defines schema 1. The client writes sandbox.cfg beside world.json using a temporary file and replacement under the installation lock for existing worlds. The server validates the file on named world startup. Missing files use turn-based combat and zero seconds (unlimited). The editor caps seconds at 4294967 for conversion to 32-bit milliseconds. Invalid files block startup. Back up the file before correcting it. The server applies combat mode to new eligible encounters and quest locations at creation. Maps created with FollowWorldMode adopt the new mode once the current combat and battle timeouts end. Legacy maps and manual overrides keep their existing availability. The server snapshots the player limit at turn start. Local sessions ignore the saved limit. Standalone servers use the configured seconds or unlimited for zero. Restart after offline edits. Live edits use the [local session channel](../Source/Engine/Shared/LiveSandbox.h). The local server validates a request against its current settings, replaces the file, then updates the rules while logic threads are synchronized. The menu displays confirmation or failure. A leftover sandbox.cfg.tmp blocks replacement. Inspect it with the server stopped before moving it aside. Multiplayer administration and restore semantics remain pending. See the [session plan](SINGLE-PLAYER.md) and [world storage layout](ARCHITECTURE.md#independent-worlds--storage-boundary).

## Player experience

Use Project Zomboid's sandbox editor as a reference for browsing and editing world rules. **Players can revisit settings after world creation, including from the Esc menu during play.** Changing a rule must preserve the current world, its characters and progress.

Use the same categories, descriptions, defaults and validation across single player and multiplayer, including cooperative play. Keep differences limited to session ownership, editing permissions, synchronization and explicitly agreed gameplay exceptions.

| Entry point | Expected behavior |
| --- | --- |
| New world | Start with defaults. Let the player customize a draft before creating the world. |
| World selection | Edit an existing world before launching it. |
| Esc during play | Open the current world's settings without leaving the session. Show when each change takes effect. |
| Multiplayer administration | Let the host or authorized administrator apply changes. Synchronize accepted rules with connected and joining clients. |

Show categories on the left and controls for the selected category on the right. Generate controls from setting definitions. Each definition supplies a stable key, category, player-facing label and explanation, value type, allowed range or choices, default and application timing. Show only categories with implemented settings.

**Restore defaults** updates the draft. **Cancel** discards unsaved edits. **Apply** validates the changes and reports what took effect, what is pending and why any change was rejected.

## Initial scope

Start with the Combat category. Add further options only when a concrete gameplay requirement calls for them. Avoid speculative switches for existing world systems.

| Setting | Agreed behavior | Proposed timing |
| --- | --- | --- |
| Combat mode | Turn-based by default in both modes. Respect an explicit real-time choice where supported. | Next combat |
| Player turn limit | Unlimited in solo play. In multiplayer the host or administrator may set a duration or disable it. Hide the countdown when unlimited. | Next turn |

Keep the saved multiplayer limit when playing solo. Explain the solo exception in the editor. Returning to multiplayer must preserve the previous choice. AI turns and unrelated timers are independent.

## Application and storage

- Support immediate application, next turn, next combat, next location load or world restart as needed. A setting that takes effect later can still be edited during play. Show the active and pending values separately.
- The server owns validation, permissions, persistence and execution. Route live changes through the running server. Use the same definitions and validation for edits made before launch. Prevent concurrent file edits from overwriting a live session.
- Proposed storage is a versioned `Server/Worlds/<WorldId>/sandbox.cfg` beside world.json. Keep one rule set per world. Switching characters or opening a world to friends must preserve it. Keep connection settings, credentials, graphics and key bindings separate.
- Define how older worlds without a settings file inherit defaults. Preserve explicit choices across upgrades. Decide how settings and pending changes follow save restoration before implementing rollback. The current backup path needs explicit coverage for files outside save/.

## First implementation checks

- [ ] Register the two Combat definitions and use them to render and validate the editor.
- [ ] Create two worlds with different settings. Edit A before launch and from Esc. Restart and verify B is unchanged.
- [ ] Change a limit during a turn and combat mode during a fight. Verify the current turn and fight continue under their original rules.
- [ ] Verify Cancel, Restore defaults, invalid input and failed writes leave the last accepted values intact until a successful Apply.
- [ ] Verify permissions, reconnect, late join and solo → hosted → solo transitions with the same world.
