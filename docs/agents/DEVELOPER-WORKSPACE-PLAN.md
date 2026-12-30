# PSU Developer Workspace — implementation plan

Status: proposed implementation programme, not a statement of shipped functionality.
Owner: Track E (shared workspace); A/B/C/D/F/H own their respective native data and commands, G reviews architecture and I shares presentation conventions. Coordinate through the existing Track E issue (#5). Do not create a second proxy or parallel overlay.

## Goal and reference

Create an in-game development desktop comparable in effectiveness to the FFXIV ARR Monitor build's Substance environment. The supplied maintainer research, SUBSTANCE-report.md (2026-10-14) and DEBUG-MENU-CASE-STUDY(1).md (2026-10-16), describes independent tool windows, a data-driven menu registry, persistent layouts, input/focus, per-window shortcuts, custom drawing, and CPU/GPU profiling. Treat these as functional precedent, not as a specification to copy proprietary code, addresses, retained-mode architecture or PS3 implementation details. ImGui is the toolkit. The purpose is to make the game itself inspectable and operable.

Baseline inspected: a09e10c7d9bdb2fd02e03a90b463b25cf38324ce. See [current architecture](../DEBUG-WORKSPACE.md), [framework](../../FRAMEWORK.md), [workstreams](WORKSTREAMS.md), [repository rules](AGENT-GUIDE.md). Existing tool registry, ShaderWall UI theme, DX9 backend, native snapshot/command boundaries and input/lifecycle owners are assets to reuse. The current seven-page fixed-width diagnostics panel, modifier-gated input and tests that enforce its geometry are migration targets, not enduring requirements. Related feature work may be in flight (including C's DoF preview PR #212); reconcile current main and unique branch changes before each implementation batch.

## 1. Product and UX contract

- A lightweight, non-interactive HUD can display FPS, frame interval, simulation cadence (only when measured), CPU/GPU time, device/profile health and optional resource telemetry. Unavailable samples are explicit, not zero.
- A separate interactive mode shows a compact top menu bar over the full game viewport: System, Graphics, Game, Scene, UI, Input, Audio, Tools. Menus automatically list registered tools, with checked visibility and discoverable shortcuts. The user can open several tools simultaneously, move/resize/collapse/close them and retain a clear view of the world. No compulsory sidebar, docking arrangement or fullscreen editor.
- Default F10 mode cycle: hidden -> interactive workspace -> HUD -> hidden, subject to reconciliation with existing shortcuts. Provide a direct hide/escape action, separate HUD toggle and menu toggle; document final bindings, avoid collisions. No sustained modifier needed. Game continues running by default. Explicitly distinguish live, paused telemetry and supported simulation controls.
- Dense but legible ShaderWall-consistent styling; consistent alignment, units, table headings, compact segmented choices, numeric editing and reset, tooltips and disabled reasons. Avoid text walls, gratuitous nesting and giant empty panels. Use stable IDs, filtered/sortable tables, clipped large lists, meaningful default sizes, keyboard navigation, searchable tool names and mouse-wheel scrolling. Inspect real screenshots at 720p, 1080p, 1440p and 4K; high DPI and windowed/fullscreen transitions must not clip navigation or strand windows.
- Persist presentation only: window positions/sizes/open state, scale, columns, filters and optional workspace presets. Store via an explicitly reviewed, versioned workspace-layout mechanism, not a second distributed gameplay INI or writes to psu-fix.ini. Atomic save on change/debounce or shutdown, recover corrupt layouts, clamp to new viewport and provide Reset Layout. Do not persist session experiments, object handles, fault latches or capture commands.
- In-world visualisation is first-class: selection labels, bounds, transforms, skeletons, emitters, light radii, camera frusta, collision geometry and UI anchors when supported. Shared screen/world projection and primitives; no second renderer or scene lifetime owner. Keep overlay drawing outside measured gameplay passes; label depth-tested versus x-ray display. No speculative fake geometry.
- Tools implement a consistent workflow: Find -> Select -> Inspect -> Manipulate (where admitted) -> Observe -> Capture. Each tool explains unavailable capabilities specifically, separates requested/applied/pending/fault/restart states, and exposes evidence of actual operation. Native identities and uncertainty are visible; don't turn candidate data into authoritative labels.

## 2. Architecture and responsibilities

Keep a single ImGui context and DX9 backend inside the existing owned proxy. Lean build remains free of ImGui. No new hook ownership, COM wrappers, secondary input paths, native code-page edits at runtime or unconditional expensive instrumentation.

1. Workspace controller: owns menu, open windows, HUD, layout state, shortcut dispatch, input mode, lifecycle and a stable selection service. Extend debug/tool_registry.h with stable string ID, visible title, category/order, default layout, optional shortcut and availability, draw callback and explicit telemetry subscriptions. Keep bounded registration and duplicate rejection; registration at startup, not while drawing. Use stable ImGui window IDs (title###id). No generic retained widget abstraction.
2. Tool modules: split debug/imgui_panel.h by domain into independently built tool implementations. Tools register once and use ordinary ImGui with a small shared widget library. No per-tool input or device code. Presentation state stays in tool-owned UI state; rendering consumes immutable typed subsystem snapshots.
3. Telemetry: reuse native owners and snapshot publication, splitting oversized snapshots by subsystem as justified. Include profile, frame/simulation tick, device epoch, generation, validity, sample age, capacity/dropped counts. Use bounded owned storage, copy data before native lifetime ends, never retain raw native pointers across frames. Subscribe while a tool is visible, pinned, recording or required by HUD; throttle heavy sampling and expose budget/drop counts. Do not add every possible collector before a real consumer.
4. Commands: typed bounded request transport with ID, target identity/epoch, payload, result and rejection reason. Preserve existing session-only semantics and owning native lifecycle boundary; no immediate arbitrary memory edits from widget callbacks. Make multiple independent commands safe within a frame; coalesce idempotent slider changes without losing one-shot actions. Revalidate handles and capabilities at application time. Show pending/applied/rejected results; cancel stale commands on teardown/profile change. Faults remain latched according to existing ownership.
5. Selection: shared typed identity (kind, owner, stable token or frame/epoch-scoped handle, generation). Cross-link tools via explicit inspect/focus actions. No inferred identity from reused addresses; unknown IDs remain unknown. Clear stale selection on scene/device/profile changes. Read-only until verified command interfaces exist.
6. Input: extend D/E's existing foreground/input capture service, not a competing Win32/DirectInput owner. Supply ImGui mouse position/buttons/wheel, keyboard events and text/IME as supported; gate delivery to game according to explicit workspace focus/capture policy. Escape/hide always works; release/reset on focus loss, alt-tab, device reset and mode change. Do not swallow input outside active UI unless explicit exclusive mode; no stuck keys, button leakage or unintended gameplay actions while editing. Keep controller gameplay independent by default; explicit controller navigation mode with deterministic handoff, dead zones and neutral-state release. Preserve fallback when capture hooks are unavailable; show read-only limitation rather than unsafe controls. Use ImGui capture/focus semantics plus existing native routing, not widget-by-widget hit recording as the long-term model.
7. Drawing: retain existing D3D9 target/device guards, state restoration, reset and owner change handling. Shared bounded primitive submissions keyed by frame/epoch; support labels, screen rects, lines, points, AABB/OBB, axes, spheres/capsules/frusta as data becomes available. Validate camera matrices/projection, near-plane clipping and screen/logical coordinate conversion. Render in a verified overlay phase; depth-aware geometry only where depth lifetime and state are valid.
8. Resource previews: graphics owner publishes safe, epoch-scoped preview handles, format, extent, pass and sample status. No raw COM borrowing after lifetime, no read/write feedback, no forced readback/stall each frame. Resolve/convert/downsample depth, HDR, multisample or non-displayable textures on demand using existing resource owner. Release on close/reset; show stale or unsupported status. Texture view includes fit/zoom/pan, channels, exposure/range and pixel probe when a bounded asynchronous readback is supported.
9. Logging/profiling: one structured event/scope vocabulary; adapters to existing trace producers, not duplicate per-track log systems. Event IDs/time/frame/severity/category and bounded payloads. Support drop counts, filters, pause/follow, export; preserve essential startup/fault evidence even when UI closed. Do not expose unbounded native strings or log every draw by default. CPU scopes via QPC (thread-local/nested), bounded frame histories; GPU timing uses supported D3D9 timestamp/frequency/disjoint query sets with delayed nonblocking reads, handles unsupported/disjoint/device loss, no flush/spin for results. Separate CPU submission from GPU execution, render FPS from simulation cadence; instrument workspace cost too. Export data with schema, units, build/profile and capture settings.

## 3. Tool catalogue and ownership

Each named tool is a distinct window or coherent set of closely related windows. Registration is data-driven. Do not create empty placeholder tools for unavailable native systems; expose limitations in implemented tools or feature health.

| Menu | Tool | Owner | Useful first delivery / subsequent scope |
|---|---|---|---|
| System | Overview / feature health | E/F | Build/profile identity, device state, install/request/applied/fault, precise blocked reason and counters |
| System | Log console | E + all | Unified searchable log, severity/category, pause, copy/export, select correlated event |
| System | Frame profiler | E/B/C | FPS/frametime history, CPU scope lanes, GPU pass timing, frame selection, zoom, export; native thread lanes as verified |
| System | Resource/memory monitor | E/C/F | Owned allocations, counts, sizes and lifetime; native/driver residency only where measured |
| Graphics | Render targets / passes | C | Scene/depth/normals/AO/bloom/glare/DoF buffers where produced; pass sequence, extent, format, preview and timing |
| Graphics | Materials and shaders | C | Filterable material/draw classifications, shader identity, parameters, lighting coverage and fallback reasons; select/highlight actual geometry if verified |
| Graphics | Effects and lighting | C | Existing AA/AF, lighting, GTAO, soft particles, bloom/glare/DoF/grade controls together with per-effect timings, live A/B, debug views and actual counters |
| Graphics | Texture inspector | C | Owned/captured texture catalog, mip/format/size, channel preview, bounded export |
| Game | Timing/animation | B | Actual render/sim cadence, existing replay/camera/LOD/prediction controls, rejection reasons, pose comparisons and timeline; playback only at verified boundaries |
| Game | Characters and player | B/A + native research | Select known instances, state, position, skeleton and supported focus; edits only with evidence |
| Game | Particle instances | B/C | Real emitter/instance rows, particle counts, actual particle colour, blend/texture metadata, origin, lighting contributions; focus/play/stop only with valid native semantics |
| Game | Event/cutscene/mission inspection | Owning native track | Known event and timeline identities/state, read-only first; verified playback controls later |
| Scene | Scene hierarchy / object inspector | C + native research | Available observed object identities, transforms/bounds, type/filter and highlight; explicit partial coverage, no invented tree |
| Scene | Camera | B/C | Existing FOV and recovered matrices; focus selected object and optional verified free camera; restore on close/exit |
| Scene | Visibility, LOD, collision | B/C | Known native tiers, bounds/visibility and LOD decisions; collision only from verified geometry |
| UI | CSD inspector | A | Logical/physical rectangles, anchors, owner, clipping, transform values, screen highlight and verified selection |
| UI | Native gallery | A | Categorised fixture list, actual spawn/pending/close status, native ownership and regression checklist; only admitted fixtures |
| UI | Fonts, textures, minimap | A/C | Atlas/glyph previews, lookup metadata and native/SDF choice; minimap transforms and overlays as supported |
| Input | Device and action monitor | D | Backend, raw/filtered sticks/buttons, deadzone graph, action routing, hotplug and focus/capture states |
| Audio | Sound instances / mixer | H | Known BGM/SE/voice and spatial source state, positioning/channel visuals, guarded playback/volume controls |
| Tools | Comparison, capture and export | E + owners | A/B session parameter snapshots, safe restore, screenshot/capture ID, log/profiler/resource manifests; no gameplay INI edits |

## 4. Implementation sprints (substantial integrated milestones)

Every sprint delivers working user-facing tools, builds and a coherent test package where applicable, not an abstraction-only PR. Work in parallel only at defined seams; Track E integrates reviewed changes from current main promptly. Runtime checks are explicit maintainer tasks when not executable locally.

### Sprint 1 — Desktop, focus and existing tool migration

Deliver the actual interactive desktop: menu registration, independent windows, normal pointer/scroll/keyboard use, layout persistence/reset, HUD and clear hide action. Migrate all seven existing pages into domain windows, not a legacy submenu. Preserve every previously functioning session command, fault display, native gallery action, graphics tuning parameter and pacing counter. Start with System Overview, Feature Health, Rendering/Effects, Timing/Animation, Input, UI Gallery and Camera. Use existing ShaderWall style and shared status/parameter widgets. Add basic input monitor to verify routing. Replace old fixed-width tests with behavior/viewport tests; keep old command and capture regression coverage.

Gate: open Effects, Timing and Gallery together; drag, resize, scroll, edit and close each independently at 720p and 4K; exit and relaunch to recover layout; no game input leakage while editing, normal input elsewhere, correct alt-tab/device reset; all old controls emit valid commands; overlay-hidden/lean builds preserve native gameplay. This is the first test package, not a shell waiting on future tools.

### Sprint 2 — Observability and profiling

Deliver actual structured console and health inspector; consolidate log producers or bridge their existing sinks with consistent event IDs/categories. Add bounded event/history stores, CPU scopes in shared frame/timing and render passes, nonblocking D3D9 GPU queries for real named passes, frame plot and zoomable CPU/GPU lanes with pause/record/export. Add typed command results and capture context as needed by these real consumers. Instrument collection/overlay overhead. Make per-pass availability and fallback clear. Include renderer, pacing and UI scopes; no claims about uninstrumented native threads.

Gate: correlate a real test action, its applied/rejected result, frame sample and logs; inspect a GPU capture with supported query path and an unsupported/disjoint path; export matching frame IDs and units; overflow drops are counted, no blocking query flush, no sample fabrication, report HUD/open/recording overhead.

### Sprint 3 — Graphics workbench

Deliver render-target previews, pass inspector and existing graphics effect controls in coherent windows. Integrate C's current renderer, lighting, GTAO, bloom, glare and DoF work, including unique pending controls after review; do not duplicate effects. Safe preview conversion/resolve and device epoch lifetime. Material table with classification, actual coverage, fallback reasons and available shader metadata. A/B presets for session values, isolated views, capture/export of selected resource on request. Profile per-pass overhead.

Gate: inspect scene/depth/normals/AO/bloom buffers that are actually available in the build; change AO/bloom controls and see output/actual state; compare enabled/disabled scene, verify native UI remains unaffected; device reset invalidates preview safely; close preview stops work; unsupported buffers identify precise reason. No mandatory readback or CPU/GPU sync each frame.

### Sprint 4 — Spatial and native UI workbench

Deliver shared world/screen primitive service, shared selection with verified camera projection, scene/object list from admitted sources and selected object inspector. Start with real observed player/scene objects, bounds and axes when available. Add UI hierarchy/element inspector with logical/physical bounds, anchors and highlight. Migrate gallery to fixture table with native handle state; maintain known fixture safety and regression tests. Add FOV/camera focus only where verified. Existing game remains primary viewport.

Gate: select an observed object and see correctly projected label/bounds under camera/resolution changes; select a native UI element and compare actual/logical bounds at 720p/4K; spawn and close admitted fixtures repeatedly without stale handles or crashes; scene transition invalidates selection; unsupported object types or incomplete hierarchy marked explicitly. No new world mutation without native evidence.

### Sprint 5 — Dynamic systems workbench

Deliver particle and animation instance inspectors, input/controller visualisation and audio source inspector. Integrate B/C/H existing telemetry and supported actions. Particle rows use actual native instance identities and particle colour, not texture tint; show emitter origin, count, blend mode, texture and light radius when recovered. Pose inspector shows native versus interpolated data and timing; focus/highlight selected instances and use Play/Stop only with verified owner/lifetime. Audio/input tools show real active channels/devices and values. Add explicit controller workspace navigation with shared D routing.

Gate: select and inspect actual moving instances, see live updates and stale removal; demonstrate at least one verified instance action where available; no changes to ordinary simulation/input/audio behavior when tools close; gamepad navigation and return to game verified; missing native interfaces recorded as research gaps rather than simulated functionality.

### Sprint 6 — Integration, usability and coverage

Review every tool against interaction/visualisation contract, cross-link selections, tool search, discoverable shortcuts, layout presets and support capture workflow. Reconcile code ownership, current docs, lean/ImGui packaging, compatibility profiles and tests; remove superseded monolithic page navigation and obsolete docs once migrated. Address observed overhead, faults, clipping and usability, not cosmetic process. Deliver one combined build with game improvements enabled per existing release policy and instrumentation off by default unless needed.

Gate: complete realistic workflows from a normal game session (see below), no conflicting ownership, no silently missing geometry or other gameplay regressions, known unavailable capabilities listed with precise reasons; repeat device reset, alt-tab, scene transition, resolution changes, restart and input recovery. Report measured performance and runtime verification status.

## 5. Cross-track delivery contract

- E owns workspace backend, menu, layout, command transport, selection, logging/profiling foundations, primitive interface and release integration. D owns native input/foreground semantics with E; C owns preview resources, render placement and graphics telemetry; A owns UI data/actions; B owns timing/animation; H owns audio; F checks profile-specific availability; G reviews architecture, regression and code quality; I shares styling/widgets where useful.
- Each new feature with a live testing need must expose a usable registered tool/control in its natural domain. Include a clear unavailable reason, applied state, measurements and a meaningful test workflow. Do not add a new hotkey cycle page or append unrelated text to a central panel.
- Instrumentation consumes established research and validated profiles; unknown native semantics go to current research records. No unchecked reads/writes, no borrowed native pointer across frame, no assumption that AOTI offline addresses or layouts apply elsewhere.
- Existing native ABI, installation/rollback, one proxy/one shipped INI, SDL3 packaging, disabled behavior, lifecycle guards and settings compatibility remain unchanged unless a reviewed change explicitly addresses them.
- Work from current main; coordinate open PRs; avoid discarding another track's unique changes. Update DEBUG-WORKSPACE.md as behavior becomes current, and AGENTS.md to require the new conventions at integration. Do not document proposed capabilities as shipped.

## 6. Acceptance and measurement

Automated tests: registry uniqueness/capacity/order and stable identity; layout load/save/reset/corrupt data, viewport resize; real ImGui host tests with mouse/wheel/key interactions and multi-window geometry at multiple resolutions; exact command payload/ack/stale/rejected behavior; focus transitions and input neutrality; bounded history, drop accounting, concurrent publication; projection/clipping; preview resource epoch/reset/release; profiler unsupported/disjoint/delayed completion; existing patch plan, signature, ABI, rollback, lean and ImGui builds, settings and package checks. Keep existing meaningful tests; replace only assumptions specific to obsolete UI.

Windows runtime: actual AOTI offline maintainer package with identified commit and preconfigured test settings; verify native/lean behavior and all enabled improvements, focus, input, windowed/fullscreen, multiple resolutions, game transitions, resource reset. Other profiles tested independently where admitted. Host mocks and compilation do not count as native acceptance.

Performance: establish before/after CPU time, GPU time, allocations/memory, dropped samples and frame interval distribution with overlay hidden, HUD visible, workspace open with typical windows, and explicit capture. Target no ongoing expensive sampling, render-target copies or GPU query collection when not subscribed; no blocking GPU query/readback on frame path. Set numerical overhead budgets after baseline measurement and record them with build/profile/hardware. Expose profiler's own cost. Report p50/p95/p99 and sample counts; never infer GPU time from CPU submission.

Representative end-to-end workflows:
1. Open Effects, Render Targets and Profiler together; tune GTAO or bloom, compare A/B, see intermediate image, pass timing and applied state, export evidence.
2. Open UI Inspector and Gallery; spawn admitted fixture, select element, see anchor/bounds, change supported scale, close and verify native state.
3. Select an observed particle/character, focus or highlight it, inspect live state/pose and verified controls; change scene and confirm stale selection disappears.
4. Diagnose an unavailable feature via Health -> specific failure -> filtered log -> capture export, without special diagnostic DLL.
5. Use controller monitor and workspace navigation; close workspace, resume gameplay with no held-input leakage; restart and restore layout without persisting experimental runtime values.

Definition of done: a developer can conduct these workflows inside the game, inspect real data, take guarded actions, see consequences, and produce actionable evidence without repeatedly rebuilding or searching raw log files. Unknown native facilities are explicitly tracked as research limitations. The workspace is an engine development tool, not a collection of debug counters.
