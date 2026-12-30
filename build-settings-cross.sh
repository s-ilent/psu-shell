#!/usr/bin/env bash
# Zig 0.15.2, x86 Windows settings utility. No game files required.
set -euo pipefail
cd "$(dirname "$0")"
source quality/capture_build.sh
ZIG=${ZIG:-zig}
if (( ! PSU_CAPTURE_COMMANDS )); then
    [[ $("$ZIG" version) == 0.15.2 ]] || { echo 'Zig 0.15.2 required' >&2; exit 1; }
fi
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# The .rc consists solely of ordinal 101 RCDATA. Emit the equivalent
# MS resource record directly (avoids a cold host resource compiler build).
if (( ! PSU_CAPTURE_COMMANDS )); then
python3 - "$tmp/schema.res" <<'PY'
import struct,sys
from pathlib import Path
b=Path('settings/settings.tsv').read_bytes()
def header(n,t,name):
    return struct.pack('<IIHHHHIHHII',n,32,0xffff,t,0xffff,name,0,0x30 if n else 0,0,0,0)
Path(sys.argv[1]).write_bytes(header(0,0,0)+header(len(b),10,101)+b+b'\0'*((-len(b))%4))
PY
fi
psu_compile "$ZIG" c++ -target x86-windows-gnu -std=c++17 -O2 -g0 -municode -Wl,--subsystem,windows \
    -DUNICODE -D_UNICODE -Ithird_party/imgui -Ithird_party/imgui/backends -Isettings/imgui -Isettings/imgui/backends \
    settings/app.cpp third_party/imgui/imgui.cpp third_party/imgui/imgui_draw.cpp \
    third_party/imgui/imgui_tables.cpp third_party/imgui/imgui_widgets.cpp third_party/imgui/backends/imgui_impl_dx9.cpp \
    settings/imgui/backends/imgui_impl_win32.cpp settings/imgui/misc/cpp/imgui_stdlib.cpp "$tmp/schema.res" \
    -ld3d9 -luser32 -lgdi32 -limm32 -ldwmapi -lshell32 -lole32 -luuid -lbcrypt -lcomdlg32 -o "$tmp/PSUSettings.exe"
if (( ! PSU_CAPTURE_COMMANDS )); then
    python3 tools/verify_settings_binary.py "$tmp/PSUSettings.exe"
fi
psu_compile "$ZIG" c++ -target x86-windows-gnu -std=c++17 -O2 -g0 -DUNICODE -D_UNICODE \
    tests/test_settings_win32.cpp "$tmp/schema.res" -o "$tmp/test_settings_win32.exe"
if (( PSU_CAPTURE_COMMANDS )); then exit 0; fi
python3 tools/verify_settings_binary.py "$tmp/test_settings_win32.exe" --console
cp "$tmp/test_settings_win32.exe" test_settings_win32.exe
cp "$tmp/PSUSettings.exe" PSUSettings.exe
echo 'SUCCESS: cross-built native x86 PSUSettings.exe'
