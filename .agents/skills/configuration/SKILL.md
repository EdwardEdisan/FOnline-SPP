---
name: configuration
description: "Use for Config templates, port selection, UI settings, file naming or FOConfig behavior. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Configuration files

## Locate the inputs

Classify the key by reader. Engine.cfg belongs to native code, Client.cfg to scripts, Mapper.cfg selects neighboring roots and Server.cfg controls the server. World rules live in Content/config.

## Work in the right tree

For session profiles, trace connection settings separately from server-owned world rules. Check defaults, overrides and effective values on a fresh stage and an upgrade. Opening a world to guests must be explicit. Verify private access after closing it. See [session management](../session-management/SKILL.md).

Trace first-run copies and update conditions in cmake/StageGame.ps1. Check FOConfig and Tools/Shared/GamePaths.cs. Preserve unknown keys, comments, encoding and independent edits.

## Verify and report

Run Build-Config.bat and tests/TestStageGame.ps1. Verify no-op bytes, changed values, a custom setting on redeploy and the actual file loaded with --dump-config.

Use [the project guide](../../../docs/DEPENDENCY-MAP.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
