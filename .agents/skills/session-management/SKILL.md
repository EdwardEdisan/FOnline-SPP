---
name: session-management
description: "Use for FOnline SPP single player, multiplayer, cooperative hosting, local server lifecycle, world switching, session rules, pause and simulation time."
---

# SPP Session management

## Identify the change

Read the [architecture](../../../docs/ARCHITECTURE.md) and [session plan](../../../docs/SINGLE-PLAYER.md). Verify planned features against the working tree before relying on them. Trace launch and shutdown from Source/Client/MainClient.cpp and Source/Server/MainServer.cpp. Record who owns the process, who may connect and which world is active.

## Preserve the world

- Keep single player and multiplayer on shared gameplay code. Cooperative play uses multiplayer rules. Separate connection policy from world rules and enforce both on the server.
- For hosted play, trace readiness, cancellation, disconnect and shutdown. Stop only a server the session owns. Check that closing guest access persists across restart.
- Treat the world as the save unit. Switching control, losing a character or opening a world to guests must preserve the timeline and other characters. Keep roster design and character mechanics separate.
- Classify timers by clock source. Pause simulation without blocking networking. Check waiting, resting and accelerated travel against scheduled events.

## Verify the affected transitions

Combine server-development and client-interface for launch flows, configuration for rules, engine-development for clocks and world-recovery for persistence. Use testing and the [regression matrix](../../../docs/REGRESSION.md) on isolated stages.

For hosting changes, exercise private play, explicit hosting, guest join and departure, then private restart. For saves, compare a shared object, two characters and a pending event after recovery. Report observed results, unsupported transitions and remaining coverage separately.
