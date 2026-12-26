---
name: game-content
description: "Use for Content data, locations, maps, dialogs, critters, items, text tables or script identifiers. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Game content

## Locate the inputs

Identify the ID, registration, source encoding and reader. Trace references across Content and Scripts, including dialog conditions, map placements, prototype inheritance and language message IDs.

## Work in the right tree

Edit the smallest source set. Preserve delimiters, placeholders, line endings and stable IDs. For maps check entrances, exits, directions, coordinates and script names. Avoid direct edits in the installed game.

## Verify and report

Build tools and Release, then run tests/TestContent.ps1 on an unused port. Add a round-trip in the owning editor and exercise the specific map, dialog or item in the game.

Use [the project guide](../../../docs/SCRIPT-MODULES.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
