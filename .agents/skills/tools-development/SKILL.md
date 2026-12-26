---
name: tools-development
description: "Use for C# editors, bundled utilities, Java launchers, FOCmd and tool packaging. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Editor development

## Locate the inputs

Find the executable, source and dependencies in cmake/ToolFolders.cmake, Tools/Build.bat and Build-Tools.bat. Some programs select a mode from the executable name. Check all consumers of shared sources.

## Work in the right tree

Edit Tools sources. Keep templates in Tools/Resources and vendor files in Tools/ThirdParty. Preserve the MacGyver DLL version. Use GamePaths for grouped and flat installations. For FOCmd follow Source/Engine/Cmd.

## Verify and report

Build-Tools.bat runs settings and data tests. Use a new published stage with tests/TestToolWindows.ps1. Verify a no-change save, an intentional edit, reopening and a real consumer. Report launch checks separately.

Use [the project guide](../../../docs/TOOLS-INTEGRATION.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
