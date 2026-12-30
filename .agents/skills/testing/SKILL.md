---
name: testing
description: "Use for reproducing failures, release regression, integration, performance and verifying fixes. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Regression testing

## Locate the inputs

Identify the revision, toolchain, configuration, test input and expected observable. Run the smallest reproducer first. Allocate a fresh directory under build and a free port. Record the exact executable and working directory.

## Work in the right tree

For session changes, cover private play, hosting and dedicated servers as applicable. Use separate client directories and a disposable world. Record server ownership, guest access and a shared world change before and after switching characters, restarting and returning to private play. See [session management](../session-management/SKILL.md).

Use the regression matrix to select native, script, content, desktop, graphics and persistence checks. Avoid simultaneous builds in one Ninja directory or shared test ports. Keep initial failure logs when retrying.

## Verify and report

Record exit codes, markers, hashes and skipped coverage. A successful window launch does not validate editing. Distinguish environment prerequisites from product defects and rerun after fixing either.

Use [the project guide](../../../docs/REGRESSION.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
