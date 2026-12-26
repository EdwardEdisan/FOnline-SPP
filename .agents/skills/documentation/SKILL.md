---
name: documentation
description: "Use for English project documentation, diagrams, paths, test reports, handoffs and agent metadata. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Documentation

## Locate the inputs

Choose the audience and verify the current behavior in scripts or source. Start with README.md, BUILD-x64.md and docs/ARCHITECTURE.md. Keep historical evidence tied to a revision. The archived roadmap does not schedule current work.

## Work in the right tree

Document commands from the correct working directory, required inputs, outputs and failure recovery. Keep cmake/Game-README.md and Game/README.md identical. Preserve existing encoding, BOM and line endings.

## Verify and report

Check local links, headings, command names and generated indexes. Verify every skill link from AGENTS.md, the YAML name and description, and each agents/openai.yaml prompt. Separate observed results from proposals.

Use [the project guide](../../../docs/PROJECT-STRUCTURE.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
