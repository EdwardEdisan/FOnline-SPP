---
name: script-indexes
description: "Use for AngelScript CSV indexes, cycle diagnostics, loader registrations and binding validation. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Script indexes

## Locate the inputs

Distinguish source includes from compiled imports. Read tests/CheckScriptsX64.cmake and the three script CSV schemas. Determine the exact role and whether the identifier is a module, path or callback.

## Work in the right tree

Run Check-x64.bat Release and tests/TestScriptRoles.ps1. Compare TestScriptCycles.ps1 output by role and TestScriptBindings.ps1 findings with the corresponding Content records. Resolve literal and dynamic calls independently.

## Verify and report

When updating indexes preserve field order, quoting and repository-relative names. Verify changed entries against source and compiler logs. Report unresolved dynamic dispatch separately from confirmed missing targets.

Use [the project guide](../../../docs/SCRIPT-MODULES.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
