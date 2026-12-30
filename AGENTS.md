# Working on FOnline SPP

Read [the architecture](docs/ARCHITECTURE.md) first and verify paths against the working tree. For a continuation, compare [the refactoring record](docs/REFACTORING.md) with Git and the named component. The [old roadmap](ROADMAP.md) is historical.

## Choose a workflow

Use the relevant project skill for the task. If the catalog omits it, read its linked file directly. Combine workflows when a change crosses boundaries.

| Skill | Scope |
| --- | --- |
| [Project audit](.agents/skills/project-audit/SKILL.md) | Trace ownership, dependencies and deployment paths |
| [Project refactoring](.agents/skills/project-refactoring/SKILL.md) | Move code and data without changing runtime behavior |
| [Build and deployment](.agents/skills/build-deploy/SKILL.md) | Build Windows x64 targets and stage isolated copies |
| [Native engine](.agents/skills/engine-development/SKILL.md) | Change C++ subsystems and verify shared consumers |
| [AngelScript development](.agents/skills/angelscript-development/SKILL.md) | Change gameplay modules and verify role bindings |
| [Game content](.agents/skills/game-content/SKILL.md) | Edit maps, prototypes, text and dialogue references |
| [Client interface](.agents/skills/client-interface/SKILL.md) | Implement screens, input, scaling and HUD behavior |
| [Mapper development](.agents/skills/mapper-development/SKILL.md) | Modify MapperGL, plugins and map editing workflows |
| [Editor development](.agents/skills/tools-development/SKILL.md) | Build and exercise desktop editors and utilities |
| [Regression testing](.agents/skills/testing/SKILL.md) | Run reproducible tests on isolated installations |
| [Documentation](.agents/skills/documentation/SKILL.md) | Maintain English guides, indexes and agent instructions |
| [Server development](.agents/skills/server-development/SKILL.md) | Implement server simulation and lifecycle changes |
| [Session management](.agents/skills/session-management/SKILL.md) | Coordinate single player, multiplayer, hosting, world continuity and time |
| [World persistence](.agents/skills/world-recovery/SKILL.md) | Test save generations, corruption and recovery |
| [Extension ABI](.agents/skills/native-extensions/SKILL.md) | Keep SDK headers and script DLLs compatible |
| [Graphics and media](.agents/skills/graphics-media/SKILL.md) | Check OpenGL, resource decoding and audio playback |
| [Configuration files](.agents/skills/configuration/SKILL.md) | Trace configuration readers and preserve user settings |
| [Dependency maintenance](.agents/skills/dependency-maintenance/SKILL.md) | Update pinned archives and verify offline builds |
| [Release packaging](.agents/skills/release-packaging/SKILL.md) | Publish a clean Game tree and verify its contents |
| [Script indexes](.agents/skills/script-indexes/SKILL.md) | Audit compiled imports and content callback bindings |
| [Repository maintenance](.agents/skills/repository-maintenance/SKILL.md) | Review Git moves, LFS files and repository hygiene |

## Protect the workspace

For session changes, follow the [session plan](docs/SINGLE-PLAYER.md). Keep cooperative play within multiplayer and preserve the same world when control changes. Verify proposed behavior against the implementation.

1. Run `git status --short` and inspect existing changes. Preserve others' edits. Distinguish source from the tracked package in `Game`, generated outputs in `build` and mutable installations in `runtime`.
2. Follow local formatting and naming conventions. Separate mechanical moves from behavior changes. Put game rules in the module that owns the mechanic.
3. Write project documentation and skill metadata in English. Use UTF-8 for new documents. Preserve existing BOM, line endings and encoding. In Windows PowerShell use `-Encoding UTF8` to read UTF-8. Inspect legacy resource bytes and the actual reader before editing. Check diffs for unintended conversions.
4. Test with copies of settings, maps, accounts and saves. Never use the player's installation as a scratch directory. Do not publish logs, caches, `Server/save`, `Server/save-backups` or recovery snapshots.
5. Keep world and character persistence on the server. Preserve component-specific configuration. Trace shared inputs and all consumers before deleting files.

## Finish the task

Select tests using [architecture section 6](docs/ARCHITECTURE.md#6-verify-a-change) and [the regression matrix](docs/REGRESSION.md). Verify commands against current scripts. Inspect new files, both staged and unstaged diffs, and `git diff HEAD --check`. Update documentation and skill paths with ownership changes. Report results, assumptions, failed attempts that affect interpretation and outstanding coverage. Keep long-running work in [the handoff](docs/REFACTORING.md).
