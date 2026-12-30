"""Actual radar commit policy and x86 native register adapter (no game execution)."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import subprocess
from source_view import source

root = _REPO_ROOT
s = source()
policy = s[s.index('static void radar_projection_value'):s.index('static u32 radar_camera_mode')]
adapter = s[s.index('static __declspec(naked) void __cdecl radar_rebuild_camera'):s.index('/* Called after the native camera update')]
with TemporaryDirectory() as d:
    p = Path(d)
    (p/'policy.inc').write_text(policy)
    for flags in [['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'test'
        subprocess.run(flags+['-fno-strict-aliasing','-I',str(root),'-I',str(p),str(root/'tests/test_radar_camera_cache.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    (p/'adapter.c').write_text('typedef unsigned int u32;\n'+adapter+'\nvoid __cdecl use(u32 *c){radar_rebuild_camera(c);}\n')
    subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/O2','/GS-','/c',str(p/'adapter.c'),'/Fo'+str(p/'adapter.obj')],check=True)
    asm=subprocess.check_output(['objdump','-d','-Mintel',str(p/'adapter.obj')],text=True)
    block=asm.split('<_radar_rebuild_camera>:')[1].split('\n\n')[0]
    assert re.search(r'push\s+ebx.*mov\s+ebx,DWORD PTR \[esp\+0x8\].*mov\s+eax,0x489ae0.*call\s+eax.*pop\s+ebx.*\bret\b',block,re.S),block
    print('x86 native rebuild adapter: EBX receiver, preserved EBX, cdecl cleanup PASS')
