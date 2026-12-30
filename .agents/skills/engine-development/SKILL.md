---
name: engine-development
description: "Use for C++ engine changes, shared headers, file management, memory lifetimes and role-specific compilation. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Native engine

## Locate the inputs

Locate the target in Source/Engine/cmake and its source list in CMake. Distinguish the Shared library from code compiled separately under role definitions. Use docs/native-inventory.csv to find direct and transitive consumers.

## Work in the right tree

For pause and time scaling, trace each timer from its clock source through scheduling and persistence. Keep network maintenance running while simulation pauses. Check a pending event across pause, resume, accelerated travel and reload for missed or duplicate execution. See [session management](../session-management/SKILL.md).

Follow ownership across initialization, shutdown, script reload and error paths. For file lookups inspect Source/Engine/Shared/FileManager.cpp and the working directory. For ABI changes include the extension workflow.

## Verify and report

Build all consumers and run Check-x64.bat Release. Run ASan for lifetime changes. Refresh the native inventory from a complete Release build and explain changes in consumer sets.

Use [the project guide](../../../docs/NATIVE-AUDIT.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
