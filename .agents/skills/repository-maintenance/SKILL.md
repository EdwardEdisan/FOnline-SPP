---
name: repository-maintenance
description: "Use for repository cleanup, renames, tracked artifacts, ignore rules, commits or release handoff. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Repository maintenance

## Locate the inputs

Inspect git status --short, git diff and git diff --cached. Compare git ls-files with ignored and untracked files. Protect local saves and work unrelated to the request.

## Work in the right tree

Check git check-attr and git ls-files --eol before a move. Keep binary data byte-identical, verify LFS objects and distinguish archived references from live paths. Update every active consumer.

## Verify and report

Inspect the final rename summary and git diff HEAD --check. For a requested commit review the selected index and LFS pointers. Push only when requested and compare the remote ref to the local commit.

Use [the project guide](../../../docs/PROJECT-STRUCTURE.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
