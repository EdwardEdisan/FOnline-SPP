# One game window and one executable

Status — native menu in progress. Original plan from revision `5d7e398`. This document records the target and migration steps. The [current session lifecycle](ARCHITECTURE.md#local-session-lifecycle) remains the implementation baseline.

## Player experience

Launch `FOnline.exe` once. Keep the same game window open from the main menu through loading, play, saving and return to the menu. Switching worlds must preserve the window, display mode and input focus. Show progress, cancellation and recoverable errors inside the game. Only Exit closes the application.

The native main menu reserves Multiplayer for the hosting and join milestone. Settings currently controls session audio. The main menu offers **Continue**, **New Game**, **Load Game**, **Multiplayer**, **Settings** and **Exit**. Cooperative hosting belongs under Multiplayer. Keep [character selection](CHARACTERS.md) separate from world selection.

## Two milestones

| Stage | Visible window | Processes during local play |
| --- | --- | --- |
| Development fallback | Windows Forms launcher, then ClientGL, then launcher again | SessionManager.exe, ClientGL.exe and hidden Server.exe |
| First milestone (in progress) | One native game window throughout | Native game client and hidden local server |
| Final target | Same native game window | One FOnline.exe hosting both client and local simulation |

Deliver the first milestone independently. A hidden server remains useful while the engine roles are being separated. The final target concerns the playable application. Assets, settings, saves, extension libraries and authoring tools can remain separate files.

## Migration checklist

### 1. Move the session menu into the native client

- [x] Trace [Menu.cs](../Tools/SessionManager/Menu.cs), [Session.cs](../Tools/SessionManager/Session.cs), [client startup](../Source/Client/MainClient.cpp), [client initialization](../Source/Client/Client.cpp) and [server startup](../Source/Server/MainServer.cpp). Identify which fonts, resources and scripts are available before a server connection or cache refresh.
- [x] Port world discovery, creation, UTF-8 display names, metadata validation and original save support to C++. Preserve WorldId, world.json and existing directory semantics.
- [ ] Give the native session manager explicit states for menu, startup, connecting, playing, saving and shutdown. Keep rendering and input responsive while it waits. Handle cancellation and startup failures without leaving a child process behind.
- [ ] Reuse the existing readiness and shutdown signals for the hidden server. Return to the menu after the final save and writer shutdown. Disconnecting from a remote server must leave that server running.
- [x] Make the native client the player entry point. Update the build and packaging together so only one target produces FOnline.exe. Retain the C# launcher as a separately named development fallback until parity is verified.

**Acceptance test** — from a cold cache, create A, play, return to the menu, create B and reopen A. Record the same window handle and client process ID across all transitions. Repeat in fullscreen and windowed modes. Verify that a busy port, failed load and cancelled start return control to the same menu.

### 2. Separate client and server lifetimes

- [ ] Extract ServerCore with explicit initialization, simulation, stop, final save and teardown. Keep a standalone server host for regression tests and dedicated operation.
- [ ] Extract ClientCore for rendering, audio, input, interface and connection handling. Preserve one graphics context across local session changes.
- [ ] Audit global and static state before linking both roles. Cover role-specific compiler definitions, GameOpt, FOQuit, timers, file paths, logs, networking, job queues, AngelScript engines and callbacks, extension ABI and shutdown order. Check MapperGL and ASCompiler wherever shared code changes.
- [ ] Move mutable role state into owned contexts. Prove each role can initialize, stop and initialize again without stale callbacks, handles or threads. Avoid changing the process working directory to switch roles.

### 3. Host local simulation inside FOnline.exe

- [ ] Keep rendering and input on the client thread. Run server simulation on its own worker threads. Preserve server authority over rules, world time, inventory, quests, characters and persistence.
- [ ] Start with the existing loopback protocol for comparison. Evaluate an in-process message queue only after lifecycle and ordering tests pass. Keep message validation and multiplayer behavior consistent across transports.
- [ ] Start the embedded server only for solo play or hosting. A remote join starts only the client. Preserve dedicated hosting through either `FOnline.exe --dedicated` or a thin Server.exe built from ServerCore. Choose the distribution option after testing headless startup.
- [ ] Stop admission, detach the client, finish pending writes, join simulation workers and release the world lock before switching worlds. Report save failures in the menu and preserve recovery data.
- [ ] Retire the Windows Forms launcher and its build dependency after verifying the native path. Remove obsolete launch helpers only after checking tools, deployment and tests.

**Acceptance test** — local play has one game process and one visible window. Repeat A → B → A with overlapping character IDs, distinct inventory, quest values and pending timers. Verify final saves, crash recovery, remote disconnect, dedicated operation and repeated teardown. Compare against the [session audit](SESSION-AUDIT.md) and [regression matrix](REGRESSION.md).

## Candidate distribution layout

~~~text
Game/
  FOnline.exe
  Data/
  Config/
  Worlds/
  Logs/
  Cache/
  Mapper/
  Tools/
~~~

Treat directory changes as a separate migration. Preserve existing Server/Worlds, original save trees, backups and component settings until a copied installation passes load and recovery checks. Keep player data out of published packages.

## First implementation task

Map cold startup and return-to-menu dependencies. Prototype a native world list before login using a disposable installation. Verify it can open without a running server, then launch and stop the existing hidden server from that window. Record findings in the [handoff](REFACTORING.md#handoff).
