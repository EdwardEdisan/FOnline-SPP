# Session audit

Initial package baseline `51af2d6`, followed by a Release x64 source build at `80ab139` on 2026-12-30. The [source run](#source-build-and-two-player-follow-up) resolves the earlier uncertainty about entering the world. See the [session plan](SINGLE-PLAYER.md) and [character notes](CHARACTERS.md).

## Decisions that affect implementation

1. Keep the local client and server. The game listener explicitly binds IPv4 loopback. Remote multiplayer needs a deliberate server hosting option. Preserve private startup by default.
2. Treat the entire world generation and matching client files as one restore unit. Keep a stable campaign identity across generations. A file number alone cannot identify a campaign.
3. Separate elapsed time, simulation ticks and calendar time. Changing the calendar multiplier alone cannot accelerate travel consistently or stop real-time combat effects.
4. Preserve the two-player scenario below when changing storage. Both clients shared one simulation and reloaded the same inventory and quest state.

## Lifecycle and ownership

~~~text
Operator -> Server --Start -> load client index -> load or create world
         -> bind local game port -> game loop -> final save -> stop
Operator -> ClientGL -> refresh cache if required -> login screen or --Start
         -> connect -> register or log in -> server resolves character
         -> login success -> game information -> map and chosen character
         -> disconnect -> server retains world and queues character state
~~~

These are separate launch paths. Cache refresh can end a connection before login. Track readiness, authentication and entry into the world separately.

| Boundary | Source evidence at baseline | Engineering consequence |
| --- | --- | --- |
| Process ownership | [Package instructions](../Game/README.md), [MainServer.cpp](../Source/Server/MainServer.cpp) line 228 and [Client.cpp](../Source/Client/Client.cpp) lines 482–490 | Server Start runs the simulation. Client Start attempts login after cache checks. A local launcher must own its child process, wait for readiness and request clean shutdown. Leaving a dedicated session must leave the server running. |
| Endpoint | [Server.cpp](../Source/Server/Server.cpp) lines 3669–3688, [transport](../Source/Client/ClientNetTransport.cpp) InitNet | The game socket binds INADDR_LOOPBACK. The separate admin listener in MainServer.cpp line 1099 is unrelated. Keep hosting independent of client RemoteHost and RemotePort. Test occupied ports and private restart after hosting. |
| Login | [ClientInterfaceMenu.cpp](../Source/Client/ClientInterfaceMenu.cpp) LogTryConnect, [ClientNetSend.cpp](../Source/Client/ClientNetSend.cpp) lines 19–94, Server.cpp lines 1540–1547 | The menu validates a name before sending. Registration and login use distinct messages. A local profile needs a defined server identity path even if the menu skips credential entry. |
| Registration and reconnect | [ServerClient.cpp](../Source/Server/ServerClient.cpp) Process_UserRegister and Process_UserLogin, lines 1466–2391 | Registration checks the name and writes a client. Login looks up ClientData by name, handles existing state or loads a client, then sends success. Trace live, queued and disk state when testing reconnect. |
| Disconnect | [Critter.cpp](../Source/Server/Critter.cpp) Client::Disconnect, Server.cpp DisconnectClient and lines 455–468, 4707–4727 | A connection, controlled character and world have different lifetimes. Verify that a returning player cannot receive stale queued state. |

## Identity and access inventory

- [Server.h](../Source/Server/Server.h) lines 414?442 index one ClientData record by name or numeric ClientId. There is no independent account-to-roster relation in this record. ServerClient.cpp registration writes last_id.txt and clients_list.txt alongside the client files. Server.cpp LoadClientsData rebuilds the index before LoadWorld.
- [ServerScriptWorld.cpp](../Source/Server/ServerScriptWorld.cpp) Global_GetPlayerId and Global_GetPlayerName use that same index. Live login resolves the player by ID, while faction notification uses the name. Keep the ID stable within a campaign. Test name lookup, disconnect queues, renamed characters, faction membership and ownership references before migrating the roster.
- Registration initializes ACCESS_DEFAULT. Process_ParseToGame has a DEV_VERSION-only access override. Server.cpp command handling and [ServerScriptCritter.cpp](../Source/Server/ServerScriptCritter.cpp) also assign access. Keep hosting authority separate from character selection. This inventory covers the native entry points. An exhaustive review of game-specific script references belongs to the future account migration.

## Persistence inventory

| Data | Reader and writer | Required check |
| --- | --- | --- |
| Client index and individual files | Server.cpp LoadClientsData, SaveClient, LoadClient and [WorldStorage.h](../Source/Server/WorldStorage.h) WriteClient | Name-derived .client files combine login material and character state. Registration can write independently of a world save. Decide which data follows a rollback before exposing slots. |
| World generation | Server.cpp SaveWorld line 4619, LoadWorld line 4756 | Automatic loading scans numbered files from highest to lowest. A new campaign needs a separate save root. Loading an older slot must not silently select a newer generation at next restart. |
| World contents | Server.cpp lines 4869–4885 | Check game information, locations, maps, critters, items, variables, holodisks, custom data, time events and script function references together. |
| Connected and disconnected clients | Server.cpp lines 4707–4749 and 5108 | Connected IDs and queued disconnected clients are collected before publication. Include unchanged inactive files from the same campaign. Verify a shared item's owner across both inventories and the world. |
| Recovery | [Restore-World.ps1](../Tools/WorldRecovery/Restore-World.ps1), [recovery test](../tests/TestWorldRecoveryX64.ps1) | Keep current and previous backups distinct from player slots. Restore on a stopped disposable server and compare every file before restart. |

Proposed import policy pending review — copy an existing complete save tree into a new campaign, preserve the original, validate the client index and reload before activation. Do not infer new account ownership from matching names across worlds. Defer account conversion and hard-mode rollback rules. Loss of the last character must leave a loadable world.

## Clock dependencies

Python 3.15.3 scanned files recursively by suffix using literal substring counts, including comments and diagnostics. These counts measure review scope only. They do not establish execution frequency.

| Tree | Files | GameTick | FastTick | SetGamePause |
| --- | ---: | ---: | ---: | ---: |
| Source/Server .cpp | 35 | 38 | 43 | 0 |
| Source/Client .cpp | 54 | 40 | 52 | 0 |

The native search used the literal prefix Timer:: and opening parenthesis. Across 435 Scripts/Server .fos files, GetTick( occurred 41 times and __FullSecond occurred 34 times.

| Clock | Evidence | Test before changing it |
| --- | --- | --- |
| Elapsed time | [Server.h](../Source/Server/Server.h) Global_GetTick returns FastTick. Server.cpp lines 538–542 schedule saves on FastTick. [Combat](../Scripts/Server/Combat/combat.fos) lines 348, 3382 and 3543 use GetTick for interrupt and shock timing. | Keep transport and maintenance responsive. Pause during a temporary combat effect and check remaining duration. Review gameplay consumers individually before changing script bindings. |
| Simulation | [Timer.cpp](../Source/Engine/Shared/Timer.cpp) lines 90–110 subtract paused intervals. ProcessCritter exits on pause. [MapManager.cpp](../Source/Server/MapManager.cpp) lines 1663–1664 compare GameTick with GlobalMapMoveTime. | Verify movement, AI and turn deadlines freeze and resume. Existing pause checks alone do not establish an active pause command. |
| Calendar | Timer.cpp ProcessGameTime scales elapsed GameTick by TimeMultiplier. Server.cpp ProcessTimeEvents compares due times with FullSecond. [World map](../Scripts/Server/worldmap.fos) line 1318 checks encounter lifetime. | Test waiting, sleep and accelerated travel across an encounter expiry. Save before a scheduled event, reload and verify exactly one execution in order. Check that changing speed preserves elapsed progress. |
| Client projection | [ClientNetSession.cpp](../Source/Client/ClientNetSession.cpp) Net_OnGameInfo reconstructs FullSecondStart and GameTimeTick locally. | Verify both clients agree after pause, resume, speed change and late join. Keep multiplayer permissions on the server. |

## Initial package reproduction and observations

From the repository root, create a fresh directory under build. Copy Game/Server once and Game/Client twice into separate writable directories. Use free ports and edit only the copies. Set Server.cfg Port and both Engine.cfg RemotePort values to 36471 for this example. Run each executable in its own directory.

1. Run `Server.exe --Start --FileLog --SmokeTest 4`. The first game loop started after about 58 seconds and committed world0001.fo. Avoid a fixed startup sleep.
2. With the copy stopped, run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests/TestWorldRecoveryX64.ps1 -ServerDirectory <staged-server> -Port 36472` from the repository root, substituting the copied directory. Exit 0. The test checked competing startup, generations, shutdown, corruption refusal, restoration and restart. It restored world0004.fo and an empty clients directory. No character field was validated.
3. Restart the first server with SmokeTest 60. After the game loop starts, launch each copy of `ClientGL.exe --Start --GraphicsSmoke 480 --ScreenWidth 1024 --ScreenHeight 768` two seconds apart. Repeat with warm caches and SmokeTest 26. Initial orchestration failed on positional Select-String arguments and a readiness timeout. Using explicit -Path and -Pattern on a fresh run resolved the harness issue.
4. Both rounds returned exit 0 for each client and server. Both clients logged successful local connections and 480 frames. The warm run loaded world0003.fo, received 786 bytes in total and committed world0004.fo. Neither round established map entry or chosen character state. The packaged copies had no prepared registered players. A successful connection does not establish simultaneous gameplay.

## Source build and two-player follow-up

From the repository root run `Build.bat Release` (exit 0). Use [StageGame.ps1](../cmake/StageGame.ps1) separately with -Profile Server and Client, distinct fresh -Dest directories, -LibDir build/x64/Source/Extensions and the same free -Port (36561 here). Copy the matching Server.exe and ClientGL.exe from build/x64/Source/Engine and duplicate the client directory before first launch. The run used build/duo, eight staged extension DLLs and two independent caches. Keep all fixtures private.

1. Warm both caches against the test server. Register AsterVale and BirchHill using 10 strength, 5 in each remaining SPECIAL attribute, Small Guns, Doctor and Unarmed. The first attempts selected restricted skills including First Aid and Lockpick and failed client validation. See [skill restrictions](../Scripts/Shared/parameters.fos). A temporary executable built from a copy of Client.cpp filled the form and called RegCheckData and INIT_NET_REASON_REG. Both received registration success. Normal logins used unmodified Release ClientGL with --Start, --UserName, --UserPass and --GraphicsSmoke. Both logs contained Local map loaded and Chosen parameters. Use only disposable test credentials.
2. For the scenario below use the [disposable loop injection pattern](../tests/TestCarTransfer.ps1) in staged main.fos. Wait for both GetPlayer results to be connected. Run each mutation once, then use read-only comparisons after restart. Use --Start --FileLog --SmokeTest with enough time for both clients. Require a successful final commit before the next run.
3. Create a bag, crowbar and knife for A with AddItem. Move both tools into the bag with MoveItem, verify two entries via GetItems, then move the knife to B. Set separate GetLocalVar values for LVAR_q_ncr_westin_quest1 (8420). Schedule a callback logging its owner and __FullSecond and returning zero. Compare temporary and persistent events in separate runs.

| Observation | Evidence |
| --- | --- |
| Two players | The same server loop observed online IDs 1 and 2. Both clients entered the game. |
| Clean restart | world0004.fo restored bag 23610 with crowbar 23611 for A and knife 23612 for B. Quest values remained 1 and 2. |
| Temporary event | Event 3498 used save=false. It did not fire after restart even as the clock passed 719649. Server.cpp SaveTimeEventsFile filters on IsSaved. |
| Persistent event | Set A's quest variable to 3. Event 3505 used CreateTimeEvent with AFTER(REAL_SECOND(36)) and save=true at 720117. After loading world0006.fo it fired once at 720837 for owner 1. Another restart reached 721247 without replay. Knife counts remained 0 and 1. |
| Disconnect and reconnect | Give B the bag. After A disconnected, move B's knife into the bag. On A's return the server observed both players, bag counts 0 and 1, contents 23611 and 23612, and quest values 3 and 2. |
| Populated recovery | With the server stopped, run Restore-World.ps1 in the isolated server directory. It preserved the old tree and restored world0009.fo with both clients from current. Both logged back in with the same bag ownership, contents and quest values. |

The local evidence files are before.log, after.log, scheduled.log, resumed.log, repeat.log, swap.log and restored.log under build/duo. This was an instrumented integration run. Server scripts exercised inventory operations and quest storage directly. Manual trading, quest dialogue, multiplayer over LAN, time controls, permanent death and switching independent campaigns remain unverified. The populated recovery used a clean backup. Deliberate corruption was tested separately on the empty package fixture.

The [world boundary](ARCHITECTURE.md#independent-worlds--storage-boundary) keeps a complete campaign together and separates session lifetime from generation selection. The proposed legacy import path copies a stopped world and preserves the source. No automatic migration was run.

## Named world follow-up

On the working tree based on `80ab139`, the rebuilt server loaded a copy of the populated fixture into A. B started empty. Both names registered independently in B, again with IDs 1 and 2. In A, BirchHill held bag 23610 with items 23611 and 23612 and the two quest values were 3 and 2. In world B, AsterVale held bag 22740 with crowbar 22741, BirchHill held knife 22742 and the quest values were 1 and 2. Both clients entered the map during A → B → A → B. SHA-256 comparisons of every file in the inactive world showed no changes. The two staged script probes read each world's fixture through the same server APIs. The test used sequential process restarts.
