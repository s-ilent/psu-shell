# Runtime logging system (#221)

## Root cause

- `core/log.inc::log_write` appended every routine subsystem to cwd-relative `psu-ui-trace.log` with no session boundary or area tag; the same file grew across launches.
- `graphics/modules/graphics_port.inc::g_emit` wrote a second routine stream to `<game>/psu-graphics/psu-graphics-trace.log`, so ordinary troubleshooting needed two files with different owners and formatting.
- Capture files were already capture-only (`PSU-Graphics-Capture-N.log`), but the bundle's `session.log` was the graphics-only stream and the offline tools expected different legacy names.

## Changes

- `core/log.inc`: single bounded routine sink; area-tagged format `[area] payload\r\n`; keeps whole-record CRLF/NUL bounded writes, LastError restoration and stack-local HighFPS batching. `log_path` defaults to `psu-fix.log`. `emit`, `log_batch_line` and `g_emit` now carry an explicit area (`ui`, `render`, `graphics`, `input`, `audio`, `timing`, `highfps`, `overlay`, `install`, `session`; Track B native-rate records use `native-rate` when integrated).
- `core/log_session.inc` (new, included after `core/log.inc`): called from `DllMain` before `read_config`/install. Writes beside the owned `dinput8.dll` and `psu-fix.ini`. The current session uses `psu-fix.log`; an existing `psu-fix.log` is moved to `psu-fix-<timestamp>-<pid>.log` at startup. If the move is blocked or the probe is inconclusive, the session uses a fresh unique name instead of appending to the old session. Every session starts with `[session] session begin id=... time=... build=... profile=... commit=... log=... module=...`; the build scripts pass the short commit (`PSU_BUILD_COMMIT`, default `unknown`). The existing `PSU UI trace v0.46: ...` status banner keeps its fields under `[install]`.
- `graphics/modules/graphics_port.inc`: `g_emit` tags every record `[graphics]`; while capturing it still writes the capture file (now prefixed), otherwise it routes through the shared sink. Routine `psu-graphics/psu-graphics-trace.log` is no longer written. `gp_paths` points the bundle's `session.log` input at the shared session log.
- Capture bundles retain `capture.log`, `session.log`, `psu-fix.ini` and image entries; only log lines gained the `[area] ` prefix.
- Tools updated to accept the new prefix and legacy unprefixed logs: `tools/report_highfps_perf.py`, `tools/report_highfps_hooks.py`, `tools/decode_draw_log.py`, `tools/audit_ui.py`, `graphics/tools/summarize_capture.py` (now reads current bundle names and legacy names), `graphics/tools/analyze_render_buckets.py`, optional log readers in tests.
- Build scripts (`build-cross.sh`, `build-imgui-cross.sh`, `build.cmd`, `build-imgui.cmd`) inject the short commit and the cross scripts pass `-fno-builtin` for freestanding x86 MSVC-target C.
- ABI imports added to `modules/win32_abi.inc` / `profiles/kernel32-x86.def`: `GetLocalTime`, `MoveFileA`, `GetCurrentProcessId` (existing kernel32 imports only).

## Format change

Every line in routine session logs and capture logs changes from `payload\r\n` to `[area] payload\r\n`. Payload text and field order are unchanged. In particular `highfps perf ...`, `highfps hooks ...`, `PSU UI trace ...`, `screen call=...`, `CSD vertices ...`, `draw_state ...`, `shader_name ...`, `present ...` and all existing fields remain intact after the prefix. Existing tools strip the optional prefix; unprefixed historical logs still parse. `psu-ui-trace.log` is replaced by the per-session `psu-fix.log` (historical files are not migrated or deleted).

## Verification

Host tests (run from repository root, Linux clang/cc, ASan/UBSan where noted):

- `cc -O2 -g -fsanitize=address,undefined tests/test_log_batch.c` - 1005 byte-equivalent batches, oversized lines, failure/short-write, LastError, 18 normal lines -> 1 append.
- `python3 tests/test_log_session.py` - first-session path/header, archive rotation on next launch, blocked-move unique split, module-path fallback, LastError.
- `python3 tests/test_startup_banner.py` - 8 status/address cases, 126 bounded logger capacity cases with `[install]`/`[ui]` tags.
- `python3 graphics/test_capture_log.py` - 36 capture write/short-write/close/abort cases and `[graphics] abc\r\n` fallback.
- `python3 graphics/test_capture_bundle.py` - ZIP entry/compression/cleanup checks unchanged.
- `python3 tests/test_report_highfps_perf.py`, `tests/test_report_highfps_hooks.py`, `tests/test_audit.py`, `tests/test_debug_monitor.py`, `tests/test_font.py`, `tests/test_framework.py`, `tests/test_input_lifecycle.py`, `tests/test_levelup_anchor.py`, `tests/test_list_row_icon.py`, `tests/test_name_input.py`, `tests/test_owner_scope.py`, `tests/test_presentation_precision.py`, `tests/test_render_lifecycle.py`, `tests/test_scene_precision.py`, `tests/test_turbo.py`, `tests/test_highfps.py`, `tests/test_highfps_post.py`, `tests/test_native_pipeline.py`, `tests/test_debug_controls.py` passed.
- Not run/blocked on this host: `tests/test_highfps_controls.py` (WSL clang lacks `i686` target; its host-only first section passed), tests needing `clang-cl`/VS or proprietary game archives/executables, and `tests/test_arrow_lifetime.py`/`tests/test_expanded.py`/`tests/test_reference.py`/`tests/test_refinement.py` pre-existing host extraction/mapping failures unrelated to logging.

Full x86 lean proxy build at commit `28d21e9` using clang-cl 23.1.5 + lld-link, x86 MSVC target, `/O2 /GS- /TC /Zl -fno-builtin`, all five TUs (`trace.c`, `modules/controller_direct.c`, `core/config_parse.c`, `core/patch_plan.c`, `modules/input_lifecycle.c`) linked with `profiles/kernel32-x86.def` and normalized: `dinput8.dll` size 990,208 bytes, SHA-256 `e28f57f2eb26320f6da2f109f003241f0097bf411e943c3d4ddb18ea2a00bc26`. `tools/inspect_build.py` and import inspection confirm the DLL imports `GetLocalTime`, `MoveFileA`, `GetCurrentProcessId`, `GetModuleFileNameA`, `CreateFileA`, `WriteFile`, `CloseHandle`, `OutputDebugStringA`, `GetLastError`, `SetLastError` alongside existing kernel32 imports only.

### ImGui x86 proxy build (closes the t4 Zig gap)

Built `build-imgui-cross.sh` from Git Bash with the required Zig 0.15.2 (`/local/.tools\zig-0.15.2\zig-x86_64-windows-0.15.2\zig.exe`, verified `0.15.2`) and the `/local/.tools\bin-fnobuiltin\clang-cl` wrapper (`/clang:-fno-builtin`). Git Bash path conversion was disabled with `MSYS2_ARG_CONV_EXCL=*` and `TMPDIR` set to a Windows path so clang-cl saw `/nologo`, `/D...` and `/Fo...` as compiler options. The build at commit `063e1f8` linked all five C TUs with `debug/imgui_overlay.cpp` and the bundled ImGui/DX9 sources.

- `tools/verify_imgui_binary.py` passed: PE32 x86 DLL, native entry RVA `0x15F400`, single undecorated export `DirectInput8Create` at RVA `0x3450`, Windows system imports only, DX9 backend and actual panel markers (`PSU Fix - diagnostics [F10]`, `imgui_impl_dx9`, `draw data submitted (pixels unverified)`), relocation directory present.
- Artifact: `dinput8.dll`, **2,243,584 bytes**, SHA-256 `379e38bcdd9fb15215f15d0d2f2b35f5143eea6c029981c2819b5ef118e0956e`.
- Import inspection confirms the logging APIs `CreateFileA`, `WriteFile`, `CloseHandle`, `OutputDebugStringA`, `GetLastError`, `SetLastError`, `GetModuleFileNameA`, `GetLocalTime`, `MoveFileA` and `GetCurrentProcessId` are present in `KERNEL32.dll`; no extra logging dependency was introduced.

## Runtime verification in the target application

Isolated install: `/local/.tools\psu-test\logging-game` (the live game at `/local/ Games\SEGA\PHANTASY STAR UNIVERSE Illuminus` and the existing SDF install at `/local/.tools\psu-test\game` were not modified). `DATA` and `DATA_Hashed` are junctions to the live game's data directories; copies of `PsuIlluminusOff.exe` (manifest-patched asInvoker copy from the existing sandbox, SHA-256 `e3075cfc203f7701f4cc6f62982749ea036a3d3759ca8b27439d827229956b0c`), `SDL3.dll` (`2aee8bc9b9dc4fdb00890013ab872dbdd4f04c2c474f9d6f96c116835d0d6ef8`) and `psu-font.sdf` (`3cf66646d933dc1a96e6164e2b13e6d69f1fb2a94a625635584cd7607e62dcd0`) were installed beside the built ImGui `dinput8.dll` (`379e38...`) and the repository `psu-fix.ini` (`2a2ee30f26fc754e982b3b804888063574008e13ad6cfa213771f7bad8958496`).

Launches used `ProcessStartInfo{UseShellExecute=false}` -> `PsuIlluminusOff.exe -PSU -OFF` with working directory = test install, from non-elevated shell (`user=SUIYAKU\maintainer admin=False`). Only the launched PID was stopped with `Stop-Process -Force` after the bounded window.

- **First launch (PID 120140, session id `20261216-114223-120140`)**: title `Phantasy Star Universe: Ambition of the Illuminus`; process remained alive through 18 s. `psu-fix.log` was created beside the DLL, 161 lines, **0 unprefixed lines**. Header: `[session] session begin id=20261216-114223-120140 time=20261216-114223 build=aoti-offline-reference profile=unified commit=063e1f8 log=/local/.tools\psu-test\logging-game\psu-fix.log module=/local/.tools\psu-test\logging-game\dinput8.dll`. Area counts: `audio=1, graphics=26, input=4, install=3, overlay=5, render=5, session=1, timing=5, ui=111`. Included `[install] PSU UI trace v0.46: hooks installed; profile=unified; build=aoti-offline-reference`, `[install] framework config=loaded ... imgui_build=1 planned=501 failed_feature=0`, `[input] controller backend=SDL3 direct reason=ready win32=0`, `[overlay] debug overlay: ...` events, `[render]`, `[graphics]` and `[ui]` lines. No `psu-ui-trace.log` and no routine `psu-graphics/psu-graphics-trace.log` were created.
- **Second launch (PID 118452, session id `20261216-114254-118452`)**: process stayed alive through 18 s and was stopped by PID. The previous session was archived to `psu-fix-20261216-114254-118452.log` (161 lines) whose first line is the original PID-120140 session header; a fresh `psu-fix.log` (163 lines, 0 unprefixed) started with the new `id=20261216-114254-118452 ... log=...` header. `python tools/decode_draw_log.py psu-fix.log` decoded the new `[ui] CSD vertices ...` lines with fields and bounds intact.

## Remaining validation

Logging creation, area formatting, installation/status lines, ImGui build, and per-session rotation are verified in the target application. Remaining user Windows gameplay work is limited to visual/long-session acceptance unrelated to whether the logging system works: confirm overlay pixels are visible (the log reports `waiting for game focus` in the unattended run), exercise a rejected/unknown executable and a graphics capture across a longer play session, and inspect the resulting bundle `capture.log`/`session.log` with the offline tools.
