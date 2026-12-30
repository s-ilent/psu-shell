# Debug workspace — current architecture

Track E owns the shared in-game ImGui frontend and stable tool registry; feature tracks own their policy controls. The frontend is linked into the shared proxy, not a separate DLL. The lean proxy has no ImGui frontend. The [developer workspace plan](agents/DEVELOPER-WORKSPACE-PLAN.md) is a proposed programme; this document describes the current tree, and later plan sprints are not implemented.

- `debug/debug_contract.h`: shared element contract (typed fields, validation, read/write dispatch). Feature areas register fields through separate provider headers: `debug/providers/engine_fields.h`, `world_fields.h`, `graphics_fields.h`, `pacing_fields.h`, `gameplay_fields.h`, `workspace_fields.h`. `debug/debug_catalog.h` assembles the one catalog used by the ImGui panel and the socket service. A `WindowDef` carries its stable id, title, menu category and `default_open`; the default catalog has six windows, 25 sections and 376 fields.
- `debug/engine_anchors.h`: profile-gated preferred-image addresses from the native research record; `debug/safe_memory.h` and `safe_memory_win32.cpp`: bounded, read-only, stable-checked memory access.
- `debug/workspace.h`: presentation-only `WorkspaceState` (per-tool visibility, collapse, position and size), shared `workspace_grid_metrics()` default sizing, and the versioned `PSU_WORKSPACE_LAYOUT 1` text format with strict parsing, viewport clamping and a default-grid reset. It holds no gameplay or session settings.
- `debug/workspace_preferences.h`: `psu_prefs::WorkspaceAppearance` and the plugin preference layout in `psu-fix.ini` under `[Workspace]`: `BackgroundOpacity` (40-100, default 94), `FontSize` (12-24 px, default 14) and `UIScale` (75-150, default 100). The parser clamps values and falls back to defaults; the updater preserves comments, unknown keys and other sections. The overlay loads values before applying style, applies changes live on the next frame, and writes back through a temporary file and atomic replace.
- `debug/ui_system.h`: shared UI entry points mirrored from ShaderWall's workspace/form patterns: toolbar shell and right-aligned status/FPS slot, pinned tab strip with a scrolling tab-content child, measured footer reserve, tool-window chrome flags, captions, and stacked description-above-slider fields. The workspace panel routes every tool window, tab strip, tab and slider field through these helpers instead of per-window layout code.
- `debug/imgui_panel.h`, `debug/imgui_overlay.cpp`: the interactive workspace (top menu bar with right-aligned live FPS, independent tool windows with pinned tab strips) and the non-interactive HUD. Every control and readout is rendered generically from the catalog.
- `debug/debug_socket.h`, `debug/debug_socket.cpp`, `debug/json_wire.h`: loopback TCP/JSON debug interface. `tools/psu_debug_client.py` is the reference client.
- `modules/debug_overlay.inc`, `core/debug_*`: native snapshot, command, lifetime and fault boundaries. The snapshot is refreshed every native frame, not only when the overlay draws.
- `third_party/shaderwall-ui/` and vendored ImGui: pinned frontend components; retain upstream notices.

## Hotkeys and focus

- F10 cycles hidden -> workspace -> HUD -> hidden. The Tools menu also lists the Appearance window for live background opacity, font size and UI scale; these values persist in `psu-fix.ini [Workspace]`.
- F11 toggles the HUD independently. Escape hides all debug UI.
- Shift+F10 cycles the size multiplier and Ctrl+F10 cycles the page while debug UI is shown.
- A shortcut acts on a fresh key edge. A key held across focus loss is tracked but does not act until it is released and pressed again.

No Ctrl modifier is needed in workspace mode: tool windows accept normal pointer input when visible and focused. The HUD is non-interactive. Bounded mouse capture is limited to installed native input hooks and eligible items (menu bar, tool windows, title bars, tabs, scroll bars and controls); controllers remain independent. This is not exclusive keyboard capture. Do not create another hotkey/input owner.

## Workspace behavior

Workspace mode draws a top menu bar over the game viewport, with live FPS/frame-interval stats right-aligned in the toolbar. Menus list only categories with registered tools (currently System, Graphics, Game, UI and Tools), with a checked visibility toggle per tool; Tools also provides Open all tools, Close all tools and Reset layout. Each tool is an independent window named `<title>###<id>` with a stable id; it can be moved, resized, collapsed and closed. On a fresh layout, the windows whose catalog entry has `default_open` true are open (PSU Debug - Engine and PSU Debug - Graphics); PSU Debug - World, PSU Debug - Pacing and PSU Debug - Gameplay start hidden. Default tool cells are compact (up to 380x300 dp at 1x scale) and can be resized up to the viewport.

Every catalog section is a tab in its window and every field is reachable from its section. Each tool window pins its tab strip in its own row at the top; only the selected tab's content scrolls beneath it. Slider descriptions are wrapped on their own line above the full-width slider so text stays inside the window. A control that cannot act remains visible and disabled, and its section shows the specific required INI flag, driver capability or lifecycle state.

Layout is saved beside the proxy DLL as `psu-workspace.layout` through a temporary file and atomic replace after a debounce, and on shutdown. It records only window visibility, collapse, position and size; session values, fault latches and capture commands are never stored. A missing, corrupt or unsupported-version file falls back to the default grid, and windows are clamped to the current viewport. `Tools > Reset layout` restores default visibility and the default grid. The F11 HUD state is not stored in the layout.

## Commands and engine data

Commands are session-only, checked against installed capabilities and applied at the owning native lifecycle boundary. Socket `set` requests enter the same command path as UI edits, and the socket protocol is unchanged. Display requested, available, applied and fault state separately; do not write code pages live, reset fault latches or rewrite the INI. Prefer existing live A/B controls over separate diagnostic executables.

Engine data shown in the Engine/World windows and exposed over the socket is read through `SafeMemory` from documented native globals/pointers; fields carry their source reference, are gated by executable profile, and report invalid/unmapped/unavailable state instead of stale values. See [debug socket and engine inspector](DEBUG-SOCKET.md) for the endpoint, protocol, field groups and memory-safety rules.

See [live controls](../evidence/live-testing-controls.md), [D12](agents/track-d/D12.md), [framework](../FRAMEWORK.md) and [E37](../evidence/e37-integration.md). The [original workspace migration note](https://github.com/s-ilent/psu-shell-dev/blob/779ca0369eab9f5c9621c77cf356c0c82fe5745a/docs/DEBUG-WORKSPACE.md) remains historical evidence; its click-through and pending-build statements are not current guidance.
