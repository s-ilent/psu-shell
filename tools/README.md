# Development tools

Use these tools from the repository root unless a script documents another invocation.

- **Build and release checks:** `tools/inspect_build.py`, `tools/fix_cross_imports.py`, `verify_*_binary.py`, `tools/verify_settings_package.py`, `tools/prepare-sdl-runtime.py`.
- **Native verification:** `tools/verify_sites.py`, `tools/verify_highfps_abi.py`, `tools/verify_input_abi.py`, `tools/verify_render_abi.py`, `tools/verify_csd_native.py`, `tools/verify_settings_native.py`, `tools/check_patch_claims.py`.
- **UI and performance research:** `audit_*.py`, `tools/decode_draw_log.py`, `tools/export_native_catalog.py`, `tools/export_highfps_timeline.py`, `report_highfps_*.py`, `tools/set_resolution.py`.
- **In-game debug interface:** `tools/psu_debug_client.py` talks to the loopback debug socket (`list`, `get`, `set`, `mem-read`, `struct-list`, `struct-read`). See [debug socket and engine inspector](../docs/DEBUG-SOCKET.md).
- **Shared Python helpers:** `tools/profile_reader.py`, `tools/source_slice.py`, `tools/source_view.py`.
- **Specialized workflows:** `audio/`, `font_bake/`, and `generate_ini_memory.py`.

Example: `python3 tools/inspect_build.py /path/to/PsuIlluminusOff.exe`. The PE inspector is shared by root and graphics research; do not maintain duplicate implementations. The native-source view for graphics remains separate because its include scope differs.

Keep raw game files, generated reports and toolchain archives outside the repository. See [tests](../tests/README.md), [quality tooling](../quality/README.md) and [native research](../docs/research/README.md).
