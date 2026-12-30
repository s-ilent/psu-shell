#!/usr/bin/env bash
# Requires clang-cl and lld-link with x86 MSVC target support, and Python 3.
set -euo pipefail
cd "$(dirname "$0")"
source quality/capture_build.sh
if (( ! PSU_CAPTURE_COMMANDS )); then python3 quality/verify_install_plan.py; fi
ui_trace_flags=()
if [[ ${PSU_UI_RESEARCH_TRACE:-0} == 1 ]]; then ui_trace_flags=(/DPSU_UI_RESEARCH_TRACE=1); fi
if [[ ${PSU_DOF_TEST_STARTUP:-0} == 1 ]]; then ui_trace_flags+=(/DPSU_DOF_TEST_STARTUP=1); fi
native_shared_flags=()
if [[ ${PSU_NATIVE_SHARED_CANDIDATE:-0} == 1 ]]; then
    if (( ! PSU_CAPTURE_COMMANDS )); then python3 graphics/tools/embed_native_shared.py --check; fi
    native_shared_flags=(/DPSU_NATIVE_SHARED_CANDIDATE=1)
fi
build_commit=$(git rev-parse --short HEAD 2>/dev/null || echo unknown)
commit_flags=(/DPSU_BUILD_COMMIT=\"$build_commit\")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if (( ! PSU_CAPTURE_COMMANDS )); then
    lld-link /lib /machine:x86 /def:profiles/kernel32-x86.def /out:"$tmp/kernel32.lib"
fi
psu_compile clang-cl --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin "${commit_flags[@]}" "${ui_trace_flags[@]}" "${native_shared_flags[@]}" /DEXPERIMENT=13 /DWORLD_LABELS=1 /DWORLD_REFINEMENT=1 /DWORLD_DIALOGUE=1 /DRADAR_REFINEMENT=1 trace.c /Fo"$tmp/trace.obj"
psu_compile clang-cl --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin modules/controller_direct.c /Fo"$tmp/controller_direct.obj"
psu_compile clang-cl --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin core/config_parse.c /Fo"$tmp/config_parse.obj"
psu_compile clang-cl --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin core/patch_plan.c /Fo"$tmp/patch_plan.obj"
psu_compile clang-cl --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /TC /Zl -fno-builtin modules/input_lifecycle.c /Fo"$tmp/input_lifecycle.obj"
if (( PSU_CAPTURE_COMMANDS )); then exit 0; fi
lld-link /nologo /dll /machine:x86 /entry:DllMain@12 /nodefaultlib /export:DirectInput8Create=_ProxyDirectInput8Create@20 /out:dinput8.dll "$tmp/trace.obj" "$tmp/controller_direct.obj" "$tmp/config_parse.obj" "$tmp/patch_plan.obj" "$tmp/input_lifecycle.obj" "$tmp/kernel32.lib"
python3 tools/fix_cross_imports.py dinput8.dll
