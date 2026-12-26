---
name: dependency-maintenance
description: "Use for third_party archives, CMake dependency pins and vendor libraries in Tools. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Dependency maintenance

## Locate the inputs

Read cmake/Dependencies.cmake and docs/DEPENDENCIES.md. Identify the upstream version, local patch set, licensing, enabled features and dependent targets. Separate native archives from managed binaries.

## Work in the right tree

Record exact provenance and SHA-256 for a replacement. Change the archive and matching CMake declaration together. Keep patches documented. Do not edit extracted files under build as the final change.

## Verify and report

Configure with an empty build directory. Rebuild affected consumers, run their format or integration fixtures and compare package dependencies. Update the dependency review with scope and date.

Use [the project guide](../../../docs/DEPENDENCIES.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
