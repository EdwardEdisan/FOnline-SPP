---
name: graphics-media
description: "Use for graphics resources, GLSL, video, sound, caches, previews and rendering performance. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Graphics and media

## Locate the inputs

Follow asset lookup from Config/Client/DataFiles.cfg to Content/assets and Source/Engine/Resources. Check cache keys, palette, direction, scale and thread ownership in Source/Engine/Graphics.

## Work in the right tree

Use the same scene, resolution and frame cap for comparisons. Keep pixel checks separate from benchmarks. A connected client profile needs a staged server and a test character on the selected map.

## Verify and report

Run check-graphics-resources and Check-x64.bat Release. Use --GraphicsSmoke 30 --CheckSpr, then the mapper camera and scene checks. Record the actual rendered scene. Report audible playback separately from decoder tests.

Use [the project guide](../../../docs/REGRESSION.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
