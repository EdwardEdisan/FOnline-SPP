---
name: release-packaging
description: "Use for distributable builds, Git LFS, Game updates, DLL synchronization and tool layouts. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Release packaging

## Locate the inputs

Check Git LFS assets and a complete Release build including FOCmd. Build-Tools.bat prepares managed outputs. Check cmake/ToolFolders.cmake and the Game README template.

## Work in the right tree

Publish with cmake/PublishGame.ps1 -Destination build/candidate using an unused path. Compare paths and hashes against Game. Verify binaries and dependencies by role. Exclude save, save-backups, caches and logs.

## Verify and report

Use a second disposable candidate for TestToolWindows.ps1 and launch checks. Confirm server startup, local connection and mapper load. Only update the tracked package when requested. Check LFS pointers and staged changes.

Use [the project guide](../../../docs/TOOLS-INTEGRATION.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
