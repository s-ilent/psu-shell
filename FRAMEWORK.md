# PSU Shell — shared framework contract

Current architecture (shared baseline on E47, b5161eae). This is the active integration contract, not a cumulative release log. Earlier implementation notes are available from [history](docs/HISTORY.md); exact test claims belong in the corresponding [integration evidence](evidence/g-baseline-integration.md).

## Build and source ownership

One owned x86 proxy (`dinput8.dll`), one plugin INI, one profile admission boundary and one checked startup transaction. The standalone Settings App is a separate executable, not another game hook owner. The remaining native C unity translation unit `trace.c` retains its ordered includes. The stateful controller owner is separately compiled as `modules/controller_direct.c`, with a narrow startup handoff and native entry declarations in `modules/controller_direct.h`. Startup configuration parsing and file loading are separately compiled in `core/config_parse.c`; `core/config.inc` publishes accepted values to existing runtime owners. The existing startup transaction is independently compiled in `core/patch_plan.c`; its record arrays and failure bookkeeping are private, and feature installers use the internal startup-only interface. The native input lifecycle and foreground service compile in `modules/input_lifecycle.c`; observer registration, focus API state and mouse capture state are private, with diagnostics still owned by the shared log service. Private implementation fragments are not independent translation units. Freestanding MSVC x86 ABI, naked assembly and compiler intrinsics must retain their calling conventions, register/stack behavior and static ownership.

| Boundary | Implementation |
|---|---|
| Shared config and log | `core/config.inc`, `core/ini_reader.h`, `core/log.inc`, `core/log_session.inc` |
| Native ABI and forwarding | `modules/win32_abi.inc`, `modules/platform.inc`, `core/system_dinput.inc`, `modules/proxy.inc` |
| Profile admission | `profiles/executable_identity.h`, `profiles/selected.h`, profile-specific adapters, `core/feature_install.inc` |
| Transaction | `core/patch_plan.inc`, `core/patch_journal.inc`, feature installers in `features/` and `graphics/features/` |
| UI | `modules/geometry_policy.inc`, owner/project scopes, font queue, radar and native draw adapters |
| Timing | `core/timing.inc`, `modules/turbo.inc`, `modules/highfps.inc` and `modules/highfps/` |
| Rendering | `core/render_lifecycle.inc`, `modules/render_lifecycle.inc`, `graphics/modules/graphics_port.inc` and its owned passes |
| Input | `core/input_focus.inc`, `core/input_lifecycle.inc`, `core/controller_actions.h`, `modules/input_lifecycle.inc` |
| Audio | `modules/audio.inc`, `audio/`, spatial and audio installers |
| Frontends | `debug/`, `modules/debug_overlay.inc`, `settings/` |

The lean build uses clang-cl/lld-link without a general CRT dependency. The ImGui cross-build uses the same MSVC-target C implementation plus Zig 0.15.2 C++17 targeting x86 Windows GNU for frontend, SDK and CRT. The settings utility uses the same pinned Zig toolchain. Build scripts and their PE verifiers are the executable source of truth, not old commands in milestone notes.

## Native admission and transactions

1. Parse and validate the shared INI, including dependencies and feature requests.
2. Identify the mapped executable at the common admission boundary. Mask original requests before common dependency expansion and mask the result again before preparation. Original PSU and online reference layouts remain unadmitted in normal builds; the integration-only PSU_ENABLE_ONLINE_SPATIAL flag admits only checked AOTI online spatial audio and diagnostics. The supplied PSUC retains narrow checked renderer/presentation support; AOTI offline has the established capability set.
3. Verify exact bytes and range for every write and read-only ABI dependency. Keep profile-specific addresses and claims distinct; a header or RTTI match alone does not prove ABI compatibility.
4. Stage patches without writes. Reject overlap and cross-feature dependency conflicts. Revalidate all dependencies and original bytes before commit.
5. Journal page segments, restore their original protection, flush instruction cache, and roll back on failure. Never reuse the startup transaction to patch code pages live.
6. On failed installation, clear effective features; report requested/effective masks and failure identity. Disabled features preserve the original behavior.

See [executable admission](docs/research/executable-admission.md), [native catalog](docs/research/README.md) and [binary-verifiable tables](research/aoti-offline/README.md). Update the catalog when discovering original functions, fields, call edges or lifetime—not just injected hook names.

## Resolution slot versus feature eligibility

AOTI offline exposes six native resolution entries. PSU Shell provides optional custom resolution selection, resolution-aware UI scaling and independent feature policies. The native INI `[screen] RESOLUTION` selects a table entry; the engine publishes the physical raster; each feature evaluates its own configuration and capability conditions.

| Native slot | Original raster | Supplied modified table |
|---|---|---|
| 0 | 640×480 | 3840×2160 |
| 1 | 800×600 | 800×600 |
| 2 | 1024×768 | 1024×768 |
| 3 | 1280×960 | 3840×2160 |
| 4 | 1280×1024 | 1280×1024 |
| 5 | 1280×720 | 3840×2160 |

- **Resolution selection:** the Settings App selects existing native entries directly and clears the override. For custom sizes it stages slot 5 and `[Display] Width/Height`. At startup, `features/resolution_install.inc` verifies the native table and readers and replaces the pair at index 5. A zero pair preserves the entire table.
- **UI:** `FEATURE_UI` installs the checked UI adapters. `eligible(w,h)` in `modules/screen_trace.inc` evaluates actual engine width and height using `psu_ui_scaled_display` in `core/display_domain.h`. Rounded 16:9 rasters above 1280×720 on both axes use the established proportional mapping. Other landscape rasters within 1280–7680 wide and 720–4320 high, W>=H, use uniform fit; the stock 1280×960 and 1280×1024 sizes retain native layout. The six original rasters use native size policy. Each owner applies its verified coordinate, lifetime and profile guards. Eligible 3840×2160 entries in slots 0, 3 and 5 share the same dimensional eligibility.
- **Radar:** on eligible rasters, the scoped camera adapters accept native display mode IDs 23–28 and use mode 28 as the reference preset. The native global display mode retains its original value. Small/large map selection uses the radar manager's separate state.
- **Scene camera:** ordinary scene-aspect correction uses the admitted custom aspect request and matching actual raster (`core/config.inc`, `modules/scene_camera.inc`). FOV has its own activation policy.
- **Other enhancements:** executable admission, feature settings, native lifecycle and capability checks determine activation.

For runtime acceptance, exercise the six stock modes, an eligible high-resolution raster from the modified native table with Width=Height=0, and the same raster through the custom override. Record slot, actual engine/backbuffer dimensions, effective feature state and owner behavior. Current source establishes the activation predicates; per-mode gameplay validation remains a separate gate. Historical implementation receipts: [resolution table](evidence/resolution-slot.md), [UI landscape fit](evidence/ui-arbitrary-aspect.md).

## Lifecycle boundaries

- **Render:** one native device/scene/Present/reset/release owner. Resource policies consume its lifecycle; preserve native targets, scene-open state, COM ownership and render state on failure. UI composition and physical scene/presentation resolution remain separate. Material AO belongs to the ambient material term, not a final scene-color multiply. Read the [renderer design](graphics/research/RENDERER-DESIGN.md) before changing rendering policy.
- **Timing:** one native pacing boundary. Turbo changes the selected interval; render replay and interpolation do not make native simulation clocks run faster. Respect native field, focus, device and failure gates. Replay is suspended for capture and turbo when required. See [Track B integration](docs/agents/track-b/INTEGRATION.md) for historical receipts, not a universal high-FPS gameplay guarantee.
- **Input:** one native factory forwarding and lifecycle path. SDL3 modern action backend and native fallback retain game action ABI, focus/hotplug/rearm and rumble ownership. The debug overlay has bounded mouse capture on eligible controls when hooks are installed; controllers remain independent. Do not add competing input hooks or assume exclusive keyboard capture.
- **Audio:** preserve the native sound root, scheduler and existing gain controls. Spatial adapters restore elevation and maintain eligible ordinary playing world sounds using native ownership and generation checks; no new audio engine or extra owned proxy. Third-party DSOAL/OpenAL Soft dependencies require separate compatibility and licensing checks before redistribution.
- **Settings:** one plugin schema/INI and original native settings contract. The editor may operate on patched executable installations. Validation and save are not executable fingerprint admission. Use same-directory temporary candidates, stale-file/process guards and atomic replacement; never create persistent INI backup copies.

## Runtime logging

- **One routine session log.** `core/log.inc` is the only routine file sink. `core/log_session.inc::log_session_open` runs at proxy load, before configuration and installation, and writes beside the owned `dinput8.dll` and `psu-fix.ini`. The current session uses `psu-fix.log`; a previous `psu-fix.log` is moved to `psu-fix-<timestamp>-<pid>.log` first so launches do not share a file. If the move is blocked, the new session takes a fresh unique name instead of appending to the old session.
- **Explicit boundary and identity.** Every session starts with `[session] session begin id=<timestamp>-<pid> time=<timestamp> build=<profile-build> profile=<profile-name> commit=<short-commit> log=<path> module=<path>`. Build scripts pass the short commit; an unknown commit is explicit. Rejected installations and unknown executables still get the session header. The existing `PSU UI trace v0.46: ...` installation banner remains under `[install]` with the same fields and duplicate suppression.
- **One line format.** Routine entries are `[area] payload` followed by CRLF, using bounded whole-record writes and preserving the original last-error contract. Existing payloads and field names are unchanged. Current areas include `session`, `install`, `ui`, `render`, `graphics`, `input`, `audio`, `timing`, `highfps` and `overlay`; Track B native-rate records use `native-rate` with their existing fields. Call sites name the area explicitly (`emit(area, ...)` / `log_batch_line(area, ...)`); graphics lines are tagged by `g_emit`. Batched periodic reports keep their stack-local batching.
- **Captures stay capture-only.** While a capture is active, `g_emit` still writes `psu-graphics/PSU-Graphics-Capture-N.log` (bundled as `capture.log`). The capture ZIP keeps its existing names: `capture.log`, `session.log` (the current routine session log), `psu-fix.ini` and selected images. Routine graphics messages now go to the shared session log instead of the former `psu-graphics/psu-graphics-trace.log`; `psu-graphics-trace.log` remains accepted by offline tools for older bundles/captures. Executable admission and disabled-feature behavior are unchanged.
- **Consumer compatibility.** `report_highfps_perf.py`, `report_highfps_hooks.py`, `decode_draw_log.py`, `audit_ui.py`, and the graphics capture tools accept both the new `[area] ` prefix and historical unprefixed logs. Do not place logs in Git.

## Live diagnostics and testing

Install checked dormant adapters once. Apply bounded session commands at the owning native frame/lifetime boundary. Keep requested, available, applied and faulted state distinct. No live native code writes, fault-latch resets or resource ownership changes mid-draw. Native hook installation and unsupported resource transitions remain restart-only.

F9 is turbo; F10 toggles the overlay; Ctrl+F10 cycles pages, Shift+F10 changes size and Ctrl+Shift+F10 opens Testing. Hold Ctrl for eligible interactive controls. Read the current [test INI](psu-fix.ini) and [live controls evidence](evidence/live-testing-controls.md); implementation and installed capabilities determine which controls are usable. Session commands must not rewrite the INI.

## Acceptance

Track E reconciles and merges reviewed topic changes against current main. Relevant host/ABI/signature tests, combined patch plans and rollback, cross-build/PE checks, and targeted Windows gameplay acceptance are distinct gates. Record exact tested revisions, executable identity, commands, evidence and unresolved limits. Do not claim live rendering, physical input, audio playback or settings interaction from mocks. Keep the single test-package contract and external dependency notices.

See [AGENTS.md](docs/agents/AGENT-GUIDE.md), [workstreams](docs/agents/WORKSTREAMS.md), [quality tools](quality/README.md), and the latest integration receipt. Historical notes do not override current source or this contract.
