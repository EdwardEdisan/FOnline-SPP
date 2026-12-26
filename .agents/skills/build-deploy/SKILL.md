---
name: build-deploy
description: "Use for CMake, MSVC, BAT entry points, tool builds, staging and installation updates. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Build and deployment

## Locate the inputs

From the repository root run Build.bat Release and Build-Tools.bat. For a single role pass client, mapper or server as the second Build.bat argument. Check-x64.bat Release includes native tests and scripts.

## Work in the right tree

Choose Deploy.bat prebuilt for Game binaries or Deploy.bat Release for local native outputs. Both take FOConfig from Game. Use a disposable checkout for deployment tests. Deploy-Tools.bat expects deployed server scripts.

## Verify and report

Run tests/TestStageGame.ps1 and tests/TestDeployServerData.ps1. Verify actual EXE and DLL sources, port substitution and preservation of locally edited files. Never discard a conflict manifest to force an update.

Use [the project guide](../../../docs/DEPENDENCY-MAP.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
