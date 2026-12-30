# PSU Shell

A shared x86 Windows compatibility and enhancement plugin for Phantasy Star Universe. This repository contains the source and development evidence, not game executables or prebuilt releases.

**Development preview:** This repository uses conservative startup settings. See [feature status and release gate](../PUBLIC-PREVIEW.md) before distributing. Experimental options are opt-in; no Windows acceptance is claimed.

## What is in the integrated build

The shared architecture supports native hooks, feature configuration and a separate settings app. See the [integration evidence](../evidence/g-baseline-integration.md) for historical validation. AOTI offline is the primary implementation and validation target.

- Resolution and uniform-fit landscape UI scaling, including radar, dialogue and native font paths; reference-axis landscape modes and ordinary offline camera aspect/FOV correction.
- High-refresh field rendering with native 60 Hz simulation preserved; F9 turbo remains separate.
- D3D9 graphics policies including anisotropic filtering, MSAA, alpha-to-coverage, higher-precision scene/presentation targets, per-pixel lighting, bloom, material AO, soft particles, display grading and optional SDF fonts.
- SDL3 controller action mapping and fusion, with native fallback and original game actions retained.
- Spatial elevation and persistent ordinary world-sound positioning through the original audio engine; optional external audio backend investigation.
- A standalone ImGui Settings App with double-click keyboard/SDL3 assignment, per-row resets, graphical calibration, search, monitor-aware modes, undo/redo, conflict and dependency indicators, configuration transfer and change review, and in-game diagnostics/live testing controls.

**Resolution selection:** choose any of the six native modes or configure a custom landscape raster through the Settings App. Resolution-aware UI correction uses the actual physical raster and applicable native guards. See the [display contract](../FRAMEWORK.md#resolution-slot-versus-feature-eligibility).

These are implemented or integrated test capabilities, not claims of universal Windows acceptance. SDF activation, world AO and spatial playback in particular still need in-game verification. Read the receipt for the exact validation scope.

## Build and test

Run the build commands from the repository root.

| Target | Linux cross-build | Windows x86 MSVC |
|---|---|---|
| Lean proxy | `bash build-cross.sh` | `build.cmd` |
| ImGui proxy | `ZIG=/path/to/zig bash build-imgui-cross.sh` | `build-imgui.cmd` |
| Settings App | `ZIG=/path/to/zig bash build-settings-cross.sh` | `build-settings.cmd` |

The cross-build uses clang-cl for native C hooks and Zig 0.15.2 for the Windows C++ frontend/CRT. The lean build also needs lld-link. The settings build produces the GUI executable and a separate development-only console self-test. Keep downloaded toolchains outside Git. See [framework contract](../FRAMEWORK.md) for the build and native ABI boundaries.

For a quick host smoke test: `python3 tests/test_components.py`, `python3 tests/test_framework.py` and `python3 tests/test_profile_reader.py`. Some native verification scripts require a privately held original executable or archive; consult the individual script and its evidence receipt. Passing host checks does not establish game runtime behavior.

## Installation and compatibility

Use a verified package from this repository, not a mixture of DLLs from different builds. Place its single owned `dinput8.dll` and `psu-fix.ini` beside the game executable. Modern controllers require the matching x86 SDL3 runtime and license at game root. Optional font data and separately reviewed external audio dependencies have their own acceptance and distribution requirements; game assets are not distributed here.

The shipped [preview INI](../psu-fix.ini) defaults unfinished features off, retains native resolution and detail settings, and enables core UI, turbo, modern controller support, forced mesh AF, MSAA and alpha-to-coverage; the runtime still verifies the executable and each native patch. The supplied PSUC (newer than AOTI) has narrow renderer lifecycle/presentation capability only. The normal package leaves online reference builds, unknown layouts and unverified original PSU layouts unadmitted. A separate integration-only compile flag permits checked AOTI online spatial audio and diagnostics; no other online native features are enabled. See [executable admission](../research/executable-admission.md).

Routine diagnostics are written beside `dinput8.dll` to a per-session `psu-fix.log` with `[area]`-tagged entries; a previous session is archived as `psu-fix-<timestamp>-<pid>.log` at the next launch. Graphics captures remain capture-only files and `psu-graphics` bundles. See [runtime logging](../FRAMEWORK.md#runtime-logging).

`PSUSettings.exe` edits the selected game's original settings and plugin INI, without persistent backup copies. It does not require an unmodified game executable for editing or launching. See [Settings App](SETTINGS-APP.md).

## Repository guide

| Path | Purpose |
|---|---|
| `trace.c` | Ordered native x86 unity translation unit |
| `core/`, `features/`, `modules/` | Shared services, checked installers and native adapters |
| `profiles/` | Executable identity, ABI/address maps and build exports |
| `graphics/`, `audio/` | Rendering and audio subsystem implementation and focused tools |
| `debug/`, `settings/` | In-game debug frontend and standalone configuration utility |
| `tests/` | Host, native ABI and integration verification |
| `tools/`, `quality/` | Development, package verification, analysis and asset preparation |
| `third_party/` | Pinned external source and notices |
| `docs/`, `research/`, `evidence/` | Current guidance, recovered native semantics, binary-verifiable records and historical validation |

Start development with the [framework contract](../FRAMEWORK.md) and [technical documentation](README.md). Internal coordination is in [agent and workstream notes](agents/README.md). For native analysis start with [semantic catalog](../research/README.md) and [AOTI offline reference](../research/aoti-offline/README.md). The [renderer design](../graphics/research/RENDERER-DESIGN.md) and [original shader reconstruction](../graphics/research/native-shaders/README.md) are authoritative research inputs.

The former release-by-release README and historical framework notes remain available in [the history index](HISTORY.md). Do not use historical test counts as evidence for current main.
