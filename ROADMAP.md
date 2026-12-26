# Historical modernization roadmap

This document is archived. Use the [refactoring record](docs/REFACTORING.md) for repository changes and [the test report](docs/REGRESSION.md) for the current baseline. The phase numbers below belong to the earlier plan.

## Phases 1–7 — original foundation

The earlier work moved the Windows build toward CMake, reproducible dependency inputs, native x64 executables, matching extensions, script compilation and isolated runtime tests. Win32 and Direct3D 9 remain historical references. See [the archived build](BUILD-x86.md).

## Phase 8 — dependencies, graphics API and tools

Completed work included PortAudio 19.7.0 and WASAPI, AngelScript 2.39.0, bytecode cache restoration, preprocessor maintenance, GLEW 2.3.1 and the OpenGL-only renderer. FOConfig consolidated client preferences. The desktop tool set was organized into separate installations. Consult [the dependency guide](docs/DEPENDENCIES.md) and [editor map](docs/TOOLS-INTEGRATION.md).

## Phase 9 — C++ modernization

The project enabled C++20, improved lifetime management for file handles, network buffers, textures, model data, script objects and sprite caches, and added shutdown and initialization diagnostics. Remaining legacy code requires case-by-case ownership and ABI review. Preserve script-visible layouts when changing shared structures.

## Phase 10 — renderer and interface

The earlier work covered menu resources, frame measurements, client and mapper scaling, borderless mode, GLSL 1.50 shaders and camera checks. An animated 3D model with representative geometry remained an open fixture. Frame-time comparisons depend on the scene and hardware.

## Phase 11 — server and persistence

The old plan covered duplicate startup prevention, scheduled and shutdown saves, backup generations and restoration. Use [the operational procedure](BUILD-x64.md#world-saves-and-recovery) for current instructions. Preserve old world data before any format experiment.

## Phase 12 — deferred automation proposals

The original plan proposed GitHub Actions with LFS, automated x64, script, memory, cache, tool and save tests, a real OpenGL environment, release manifests with SHA-256 values and both clean and update deployment checks. These are historical proposals. No CI or release publication is implied by this record.
