# Settings App — current developer guide

Track I (#60) owns the standalone x86 ImGui settings utility. It edits the original game's native settings and the shared `psu-fix.ini`, supports installation selection and launching, and exposes only settings with actual runtime consumers. The UI should use simple player-facing labels and tooltips, not native addresses.

## Implementation and build

- `settings/app.cpp`: window, editor and launcher.
- `settings/settings.tsv`, `settings/schema.h`, `settings/native_defaults.h`: schema and recovered native settings.
- `settings/config_win32.h`, `settings/plugin_ini.h`, `core/ini_reader.h`: configuration read/save and shared plugin lexical parser.
- `settings/controller_capture.h`, controller editor/probe helpers: SDL3 binding and device workflow.
- `build-settings-cross.sh`: Zig 0.15.2, x86 Windows GNU, embedded native schema; builds GUI and development console self-test.
- `build-settings.cmd`: x86 MSVC build of GUI.

The normal game package contains the validated `PSUSettings.exe`, not the developer console self-test. Run the existing binary and archive identity checks on the same revision as the distributed game proxy. SDL3 is the shared app-local root x86 runtime; do not create a separate dependency directory.

## Settings semantics

- The Display page selects an existing native table entry and clears the override, or stages slot 5 with custom width and height. Feature eligibility follows each runtime owner's configuration and capability conditions. See the [display contract](../FRAMEWORK.md#resolution-slot-versus-feature-eligibility).

- Patched executables are valid editor/launcher inputs. Executable size and masked hash are not admission requirements; optional native resolution table metadata may fall back to clearly labelled standard choices.
- Keep native missing-key defaults, explicit stored values and maintainer test INI values distinct. Do not silently replace original settings.
- Preserve validation and transactional save semantics: same-directory temporary candidates, stale-file and process guards, atomic replacement and cleanup. **No persistent INI backup copies or numbered files.** Do not delete user-created files.
- Keep unknown plugin INI data and startup-only audio keys, even when the editor does not expose those features. Runtime feature admission and native signatures remain the proxy's responsibility.
- Retain responsive message-aware idle rendering. The circular arrow restores the inherited/default draft value, not executable metadata; resolution reset clears the native slot and override dimensions. Metadata loads on initial load, reload and installation switch. Save remains explicit.
- Keyboard and SDL3 controller rows select on single click and listen on double click; per-row reset removes the explicit binding. Preserve physical scan codes (including left/right modifiers and numpad distinctions), manual editing and native backend selection. Escape can be a binding; use Cancel listening to stop. Keyboard listening cancels on timeout, focus/page/save/reload/revert; SDL3 retains neutral/stability checks.
- Movement response is always radial in the shared SDL policy and preview. The legacy RadialMovement key remains parseable and preserved but has no ordinary movement effect or UI option; camera shape remains selectable. Do not introduce unrelated native features through the editor.

## Current editing workflows and presentation

- Graphical stick calibration shows live raw and shared-policy output; Apply suggested dead zones remains staged. Global search (Ctrl+F) navigates to fields without editing; monitor mode browsing is session-only, and the shared landscape validator admits custom rasters.
- Undo/Redo span both drafts; Revert is undoable. Review groups linked settings, supports restore saved and navigation, and previews imports before applying. Binding conflict warnings are advisory. Portable `.psusettings` transfer excludes installation paths and unknown INI records, preserves absent/empty distinctions, and writes no live INI until Save. Physical SDL mapping writes are outside draft history.
- V4 uses compact AOTI-inspired host-only chrome and icon-based Undo/Redo. Revert is the toolbar discard action; Reload files remains in Advanced. No changes to in-game overlay or vendored ImGui. See [the E38](../evidence/e38-integration.md) and [E41](../evidence/e41-integration.md) receipts, and [historical notes](agents/track-i/HISTORY.md) for detailed original implementation and verification records.

- V4 control refinement aligns choice groups and search controls, uses compact binding markers and review dialogs, and keeps precise calibration and inheritance detail in tooltips. See [I07](../evidence/i07-v4-controls.md) for the original validation receipt.

- Closing, reloading or switching installations with unsaved edits offers Save, Discard or Cancel through the native confirmation dialog. Cancel is the default; failure or partial save stops departure. Discard does not modify the previous drafts until a new load succeeds. Ctrl+S saves outside active text/widget edits, modal dialogs and binding capture. The existing save, stale-file, game-process and readback checks remain authoritative.

- I11 adds a schematic layout preview on Display and Game UI, illustrative vertical FOV on Graphics, preferred-resolution staging, temporary monitor identification labels, and a refresh-aware suggestion for existing render-rate choices. The preview uses the existing UI domain/fit helper, does not write missing defaults, and is not a pixel-exact HUD or game camera capture. Suggestions use the selected monitor's current desktop refresh (not the advertised maximum); do not change refresh or enable HighFPS. Actual game output placement remains a runtime dependency. See [I11](../evidence/i11-display-preview.md).

## Current acceptance

E41 and E42 rebuilt both settings targets. E37 also verified 118 scan-code tokens, 24 shared binding frames, 786 field frames, radial/fusion cases and landscape resolution parsing. These are integrated host and build results, not hardware or Windows acceptance. See [E37](../evidence/e37-integration.md) and the [I06 release gate](agents/track-i/I06.md). The actual Windows save, launcher, hardware input and UX acceptance are distinct from cross-builds and mock tests.

Consult the [Track I historical notes](agents/track-i/README.md) for original decisions, benchmark receipts and earlier schema counts, and the [pre-cleanup complete settings history](https://github.com/s-ilent/psu-shell-dev/blob/76140298c8a6455fa3faca05ed63de562402ad6d/docs/SETTINGS-APP.md) for the former cumulative document. The [native settings catalog](../research/aoti-offline/SETTINGS.md) and [coverage table](../research/aoti-offline/settings-coverage.tsv) retain original-engine facts separately from the editor implementation.
