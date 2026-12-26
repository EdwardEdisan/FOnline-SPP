---
name: native-extensions
description: "Use for Source/Extensions DLL exports, engine bindings, script ABI or unloading. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Extension ABI

## Locate the inputs

Find the owning target in Source/Extensions/CMakeLists.txt. Follow the SDK header in Source/Extensions/SDK through CMake generation and compare the actual role-specific native definitions.

## Work in the right tree

Keep the same architecture, runtime library and ABI across all consumers. Review field widths, offsets, callback lifetimes, calling conventions and ownership. Preserve logical library names in scripts.

## Verify and report

Run Check-x64.bat Release and ASan. Review ABI tests, unload checks, script compilation and the changed function in its actual role. Verify all eight DLLs in the staged scripts directory.

Use [the project guide](../../../docs/NATIVE-AUDIT.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
