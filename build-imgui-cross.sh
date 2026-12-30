#!/usr/bin/env bash
# Linux x86_64 host; Zig supplies Windows SDK/CRT equivalents. Keep the
# established MSVC-target C compiler for native inline assembly hooks.
set -euo pipefail
cd "$(dirname "$0")"
source quality/capture_build.sh
if (( ! PSU_CAPTURE_COMMANDS )); then python3 quality/verify_install_plan.py; fi
ZIG=${ZIG:-zig}
CLANG_CL=${CLANG_CL:-clang-cl}
if (( ! PSU_CAPTURE_COMMANDS )); then
    [[ $("$ZIG" version) == 0.15.2 ]] || { echo 'Zig 0.15.2 required for reproducible build' >&2; exit 1; }
fi
perf_flags=()
if [[ ${PSU_PERF_TRACE:-0} == 1 ]]; then perf_flags=(/DPSU_PERF_TRACE=1); fi
ui_trace_flags=()
if [[ ${PSU_UI_RESEARCH_TRACE:-0} == 1 ]]; then ui_trace_flags=(/DPSU_UI_RESEARCH_TRACE=1); fi
if [[ ${PSU_DOF_TEST_STARTUP:-0} == 1 ]]; then perf_flags+=(/DPSU_DOF_TEST_STARTUP=1); fi
native_shared_flags=()
if [[ ${PSU_NATIVE_SHARED_CANDIDATE:-0} == 1 ]]; then
    if (( ! PSU_CAPTURE_COMMANDS )); then python3 graphics/tools/embed_native_shared.py --check; fi
    native_shared_flags=(/DPSU_NATIVE_SHARED_CANDIDATE=1)
fi
build_commit=$(git rev-parse --short HEAD 2>/dev/null || echo unknown)
commit_flags=(/DPSU_BUILD_COMMIT=\"$build_commit\")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
psu_compile "$CLANG_CL" --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin /DPSU_WITH_IMGUI "${perf_flags[@]}" /DPSU_ZIG_CROSS "${commit_flags[@]}" "${ui_trace_flags[@]}" "${native_shared_flags[@]}" /DEXPERIMENT=13 /DWORLD_LABELS=1 /DWORLD_REFINEMENT=1 /DWORLD_DIALOGUE=1 /DRADAR_REFINEMENT=1 trace.c /Fo"$tmp/trace.obj"
psu_compile "$CLANG_CL" --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin /DPSU_WITH_IMGUI /DPSU_ZIG_CROSS modules/controller_direct.c /Fo"$tmp/controller_direct.obj"
psu_compile "$CLANG_CL" --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin /DPSU_WITH_IMGUI /DPSU_ZIG_CROSS core/config_parse.c /Fo"$tmp/config_parse.obj"
psu_compile "$CLANG_CL" --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin /DPSU_WITH_IMGUI /DPSU_ZIG_CROSS core/patch_plan.c /Fo"$tmp/patch_plan.obj"
psu_compile "$CLANG_CL" --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin /DPSU_WITH_IMGUI /DPSU_ZIG_CROSS modules/input_lifecycle.c /Fo"$tmp/input_lifecycle.obj"
psu_compile "$ZIG" c++ -target x86-windows-gnu -std=c++17 -O2 -g0 -shared \
    -Ithird_party/imgui -Ithird_party/imgui/backends \
    "$tmp/trace.obj" "$tmp/controller_direct.obj" "$tmp/config_parse.obj" "$tmp/patch_plan.obj" "$tmp/input_lifecycle.obj" profiles/dinput8-export.def debug/imgui_overlay.cpp debug/safe_memory_win32.cpp debug/debug_socket.cpp \
    third_party/imgui/imgui.cpp third_party/imgui/imgui_draw.cpp \
    third_party/imgui/imgui_tables.cpp third_party/imgui/imgui_widgets.cpp \
    third_party/imgui/backends/imgui_impl_dx9.cpp \
    -ld3d9 -limm32 -lgdi32 -luser32 -lws2_32 -lkernel32 -o "$tmp/dinput8.dll"
if (( PSU_CAPTURE_COMMANDS )); then exit 0; fi
python3 tools/verify_imgui_binary.py "$tmp/dinput8.dll"
cp "$tmp/dinput8.dll" dinput8.dll
echo 'SUCCESS: cross-built ImGui-enabled x86 dinput8.dll'
