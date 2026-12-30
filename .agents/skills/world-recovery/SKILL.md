---
name: world-recovery
description: "Use for world or character saves, backup rotation, restore scripts and FOCmd readers. Applies to the FOnline SPP Windows x64 repository."
---

# SPP World persistence

## Locate the inputs

Start with Source/Server/WorldStorage.h, Tools/WorldRecovery/Restore-World.ps1 and tests/TestWorldRecoveryX64.ps1. Identify the active installation, stopped test server, world number and its client files.

## Work in the right tree

For world slots, verify the world, active and inactive characters, clock and pending events belong to one generation. Change a shared container with two characters in sequence. After recovery check both inventories and the container for missing or duplicated items. See [session management](../session-management/SKILL.md).

Copy the entire test world first. Operate on disposable data only. Preserve save, save-backups and previous recovery directories. Never use an active server or replace a player's world during a test.

## Verify and report

Use TestWorldRecoveryX64.ps1 with -ServerDirectory and an unused -Port. Check both save manager paths with tests/CheckWorldX64.cmake. Confirm restored hashes, load markers and a specific character field.

Use [the project guide](../../../docs/REGRESSION.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
