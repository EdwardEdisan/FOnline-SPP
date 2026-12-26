---
name: project-audit
description: "Use for repository inventories, dependency analysis, duplicate files and impact reviews before a move. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Project audit

## Locate the inputs

Start with git ls-files and git status --short --ignored for the affected path. Record the tracked source, generated copy, shipped copy and mutable installation separately. Compare hashes before classifying duplicates.

## Work in the right tree

Trace reads and writes through cmake/StageGame.ps1, cmake/DeployServerData.ps1 and cmake/PublishGame.ps1. Include paths assembled from components and relative working directories. Check the native and script CSV indexes against their generators.

## Verify and report

Report one row per dependency with the consumer, evidence and action. Flag ignored player data separately. A matching filename alone does not establish ownership.

Use [the project guide](../../../docs/DEPENDENCY-MAP.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
