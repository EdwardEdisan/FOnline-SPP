# Refactoring record

The seven-stage restructuring finished at [d7a5509](https://github.com/EdwardEdisan/FOnline-SPP/commit/d7a5509). Current work is tracked by actual changes and [regression evidence](REGRESSION.md). The [archived roadmap](../ROADMAP.md) uses a different numbering scheme.

## Completed work

| Stage | Result | Where to verify |
| --- | --- | --- |
| 0. Architecture and audit | Defined ownership, runtime boundaries, path checks and migration evidence. | [Architecture](ARCHITECTURE.md), [directory inventory](PROJECT-STRUCTURE.md) |
| 1. Baseline | Isolated game, editor, content and world checks. Tested backup recovery and protected mutable state. | [Windows guide](../BUILD-x64.md) |
| 2. Deployment | Unified stage profiles, component-specific ports, manifest conflict detection and retirement of replaced source files. | [Deployment map](DEPENDENCY-MAP.md) |
| 3. Tools | Centralized sources, shared libraries, resource templates and managed tests. Preserved separate tool entry points. | [Tool integration](TOOLS-INTEGRATION.md) |
| 4. Content | Established Content roots for dialogs, maps, text, prototypes and art. Tested edits with actual readers. | [Content test](../tests/TestContent.ps1) |
| 5. Scripts | Established role roots, grouped server logic, eliminated observed import cycles and checked data registrations. | [Module indexes](SCRIPT-MODULES.md) |
| 6. Native roles | Split client, mapper, server and compiler implementation, removed the embedded single-player path and separated target builds. | [Native audit](NATIVE-AUDIT.md) |
| 7. Cleanup | Retired obsolete trees and binary copies, consolidated deployment and verified a clean build and publication. | [Current layout](PROJECT-STRUCTURE.md) |

## Migration evidence

- [da7fbd0](https://github.com/EdwardEdisan/FOnline-SPP/commit/da7fbd0) removed the former Nevada art archive and dependent prototypes. The cleanup retired 1,393 dependent prototypes and resolved retained graphics references. Preserve the supported archive list when editing assets.
- [9922e3b](https://github.com/EdwardEdisan/FOnline-SPP/commit/9922e3b) retired tracked PReloaded, other and legacy files. The editor migration retained 36 required inputs. Ten template and companion files moved into Config, five world configuration files into Content/config and 21 resource files into Content. Local installations stayed outside version control.
- The client naming transition separated Engine.cfg, Client.cfg and Resources.cfg. Script options use [General]. DataFiles.cfg remains the entry point. Older customized settings may require manual reconciliation.
- [d7a5509](https://github.com/EdwardEdisan/FOnline-SPP/commit/d7a5509) moved 225 inputs and retired four nested repository metadata files. The 461 native inventory rows retained the same compile and include consumers after path normalization. The three generated headers matched the earlier build. Six launcher modes were checked with temporary executable probes.
- The clean local checkout built Release, the three isolated targets, C# tools and FOCmd. Publication matched all 2,453 tracked Game paths. Among non-EXE and non-DLL files, 79 text files differed only by line endings. Preserve existing bytes when reviewing regenerated packages.

## Working conventions

Edit the source that owns a file. For changes made through an installed editor, review the saved copy before moving it back to source. Test installation updates separately from first installation. Use an unused destination for publication. Keep server progress and backups out of Git.

## Handoff

[Sandbox Settings](SANDBOX-SETTINGS.md) is the planned shared world editor for gameplay rules. Keep settings editable from Esc after world creation. Start with combat mode and the player turn limit. Storage and application timing are proposals pending implementation.

Combat design decision — [turn-based by default](SINGLE-PLAYER.md#design-decisions) in both modes. Solo player turns are unlimited. Multiplayer hosts and administrators can set or disable the turn limit. At 66786e8 the client template still selects real time (1) and server character initialization maps ANY to REAL_TIME. Implementation and gameplay verification remain open.

Long-term target from `5d7e398` — [one game window and one executable](SINGLE-EXECUTABLE.md). Start the native menu work by checking which resources are available before login with an empty cache. Keep the hidden server until the client and server lifetimes are isolated.

From 9261be4, Build.bat Release and Deploy.bat Release stage the native ClientGL menu as FOnline.exe and keep SessionManager.exe for comparison. Run [TestNativeWorldMenu.ps1](../tests/TestNativeWorldMenu.ps1) for the cold-cache login loop. WorldMenu.cpp also supports recoverable removal of named worlds under the server lock. The native main menu now uses precise save times for Continue. TestNativeWorldMenu.ps1 passed A, B, Continue to B and reopening A at login in one HWND. Settings adjusts session audio. TestNativeWorldMenu.ps1 with a copied AsterVale fixture loaded a map and chosen parameters, disconnected directly and returned to the menu. SandboxSettings.h now validates named world preferences in the client and server. Next verify gameplay exit through the UI, fullscreen, failed startup and cancellation. The [stage 4.1 source audit](COMBAT-AUDIT.md) identifies competing mode inputs and the client deadline gate. Stage 4.2 routes combat mode through WorldCombat.h, GM_GlobalInvite and the read-only server binding __WorldCombatMode. Run tests/TestWorldCombat.ps1 after a Release build. Stage 4.3 adds TurnClock.h and matched client/server turn messages. Check-x64.bat Release passed with 573 existing binding diagnostics. See COMBAT-AUDIT.md for the 32-second solo and timed standalone probes. Verify live two-client reconnection, NPCs and natural encounters. Stage 4.4 adds Esc editing for named local sessions via LiveSandbox.h. The server writes sandbox.cfg and synchronizes rule changes. FollowWorldMode marks new eligible maps. Use TestNativeWorldMenu.ps1 with -CheckLiveRules and the disposable ID 1 login fixture. Remote administration is still pending.

The [local session launcher](ARCHITECTURE.md#local-session-lifecycle) now coordinates startup, readiness, world selection and shutdown. Build and deploy Release, then use FOnline.exe at the installation root. Run [TestSessions.ps1](../tests/TestSessions.ps1) in Windows PowerShell after the full build. Multiplayer hosting, account selection and named save slots remain separate work.

Session work based on `80ab139` — [two Release clients](SESSION-AUDIT.md) entered the same world. Inventory, nested items and quest values survived restart, reconnect and populated recovery. A persistent event fired once after restart. The server now selects [independent worlds](ARCHITECTURE.md#independent-worlds--storage-boundary) at startup. Run [TestWorldIds.ps1](../tests/TestWorldIds.ps1) after a Release build. Next, review server rules and multiplayer entry. Leave character design separate.

For the post-migration validation, see [the regression matrix](REGRESSION.md). Preserve the first failure and rerun evidence for any change to test infrastructure. Review remaining data diagnostics before interpreting an unregistered string as a live defect. Record future work against the revision and component actually changed.
