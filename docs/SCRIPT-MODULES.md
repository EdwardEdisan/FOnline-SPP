# AngelScript modules and content bindings

## Registration and deployment

Start at [scripts.cfg](../Scripts/scripts.cfg). A role's scripts section selects modules and its bindings section selects functions. A physical source may serve multiple roles. The [source collector](../cmake/ScriptSources.ps1) collects .fos, .h and .header inputs. It removes each role prefix. `Server/{AI,Combat,Locations,Maps,NPC,Quests}` and `Shared/Combat` are organizational groups whose files deploy by basename. Other relative subdirectories remain intact. For example, `Scripts/Client/client/client_CarTracker.fos` becomes `Server/scripts/client/client_CarTracker.fos`. Case-insensitive collisions block staging.

Server mechanics live under [Scripts/Server](../Scripts/Server/) with Combat, NPC, AI, Maps, Quests and Locations. Keep a location's behavior together. Client presentation belongs in Scripts/Client and editing callbacks in Scripts/Mapper. Scripts/Shared carries reusable definitions. The prefix disappears in the installation, so moving a file may change its registered identifier.

## Review a change

1. Find the registration, includes, imports, event signatures and all string-based callbacks. A content field may specify the module and function in different records.
2. Update the smallest coherent set. Keep prototypes, text IDs and dialog references aligned. Resolve a cycle by placing the shared contract below both callers or moving behavior to its owner.
3. Run `Check-x64.bat Release`. Review Server.log, Client.log and Mapper.log under build/x64/script-check. Run `tests/TestScriptRoles.ps1`, `tests/TestScriptCycles.ps1` and `tests/TestScriptBindings.ps1` from PowerShell. Use `Check-Scripts.bat` after deployment to check installed scripts.
4. For a runtime callback load the actual map, dialog or item. Verify the expected state change and any persistence after restart. The compiler generates an IntelliSense header in its test folder. The game server does not need the old IDE projects.

## Indexes

| File | Purpose |
| --- | --- |
| [script-inventory.csv](script-inventory.csv) | Group and source, server loading, includes and observed content fields |
| [script-dependencies.csv](script-dependencies.csv) | Source, relation kind, target and line, including scripts.cfg registrations |
| build/x64/script-check/BindingIssues.txt | Diagnostics from the current binding run, including review items |

Keep registration rows and line numbers in sync. A textual include, a module import, a loader binding and a content callback are different relationships. Use compiled imports for graph analysis. TestScriptRoles compares the literal loader index and warns on unregistered content targets. The current index covers 362 distinct module names, 84 script bindings and 113 content targets.

| Role | Compiled modules | Import edges before and after cleanup | Modules in cycles after cleanup |
| --- | ---: | ---: | ---: |
| Server | 311 | 1483 → 1442 | 0 |
| Client | 61 | 209 → 205 | 0 |
| Mapper | 13 | 24 → 24 | 0 |

The per-role total of 385 includes modules shared across roles. The cleanup removed 17 direct mutual import pairs. TestScriptCycles checks the wider graph too.

## Content references requiring review

| Source under Content | Target |
| --- | --- |
| dialogs/q_cooper.fodlg, lines 9 and 32 | quest_raiders@d_WrongPlayer and quest_raiders@r_MapDataFree |
| maps/arena.fomap, lines 7–8 | map_arena@map_init |
| maps/sierra_caves_lvl1_vault9.fomap, lines 7–8 | Mk2@MapWaste::WasteLvl1 |

The earlier audit did not find these files in dialogs.cfg or Locations.cfg. Check dynamic loading before changing or deleting them. Warnings are tracked separately from compiler errors. See [the regression report](REGRESSION.md) for the current diagnostic counts.
