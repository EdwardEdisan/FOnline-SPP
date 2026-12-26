---
name: angelscript-development
description: "Use for .fos modules, script API calls, events, imports, shared declarations and gameplay changes. Applies to the FOnline SPP Windows x64 repository."
---

# SPP AngelScript development

## Locate the inputs

Follow Scripts/scripts.cfg into the correct role and trace literal callbacks from Content. Keep combat, AI, NPC, quest and location logic in the owning module. Use Scripts/Shared only for declarations or logic required by multiple roles.

## Work in the right tree

Preserve function signatures and module identifiers. Check includes and imports separately. Avoid mutual imports by extracting the minimum stable contract. Inspect cmake/ScriptSources.ps1 before moving a module.

## Verify and report

Run Check-x64.bat Release and tests/TestScriptRoles.ps1. Inspect all three compiler logs, cycle output and BindingIssues.txt. Execute the changed event with the corresponding content and verify the resulting state.

Use [the project guide](../../../docs/SCRIPT-MODULES.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
