from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    for name in ('test_highfps_controls','test_highfps_live_owner'):
        exe=Path(d)/name
        subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined',str(root/'tests'/(name+'.c')),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    # Check fixed-width snapshot layout on both halves of the hybrid build.
    for target,lang,std in [('i686-pc-windows-msvc','c','c11'),('i686-w64-windows-gnu','c++','c++17')]:
        subprocess.run(['clang','--target='+target,'-x',lang,'-std='+std,'-ffreestanding','-fsyntax-only','-I',str(root),'-'],input='#include "debug/debug_api.h"\n',text=True,check=True)
    print('MSVC x86 C / GNU x86 C++ snapshot layout PASS')
