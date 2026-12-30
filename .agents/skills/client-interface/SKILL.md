---
name: client-interface
description: "Use for ClientGL layouts, interface scripts, mouse and keyboard input, inventory, HUD or world map interaction. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Client interface

## Locate the inputs

Trace the screen through Source/Client/ClientInterface files and Scripts/Client. Locate the input handler, coordinate transform, layout rectangle and rendering call. Inspect Engine.cfg and Client.cfg separately.

## Work in the right tree

For session menus, distinguish choosing a world from switching the controlled character. Derive pause, save and hosting actions from server permissions. Check failed startup and cancellation return to a usable menu without leaving a local server behind. See [session management](../session-management/SKILL.md).

Keep hit testing and drawing in the same coordinate space. Check automatic scaling and a manual scale with different aspect ratios. Account for modal overlays, focus and cancellation.

## Verify and report

Build.bat Release client stages ClientGL. Run --GraphicsSmoke 60 with --CheckHud or --CheckInventory and --FileLog. Test --CheckScale and --CheckWorldmap separately where appropriate. Record viewport and interaction results.

Use [the project guide](../../../docs/ARCHITECTURE.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
