---
name: project-refactoring
description: "Use for reorganizing modules, splitting files, renaming directories and retiring compatibility paths. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Project refactoring

## Locate the inputs

Review docs/REFACTORING.md and establish a passing baseline. Check encoding, line endings, LFS attributes, imports, command-line entry points and package templates. Preserve local edits.

## Work in the right tree

Move a cohesive unit with git mv. Update the build graph, includes, string identifiers, role registrations and consumers together. Keep behavior changes reviewable separately. Search slash variants, filename case and bare names.

## Verify and report

Use clean and incremental deployments, compare inventories and run the affected component. Check git diff HEAD --check and inspect untracked files. Record the evidence and outstanding scenarios.

Use [the project guide](../../../docs/REFACTORING.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
