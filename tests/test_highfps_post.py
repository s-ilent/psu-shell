from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    for flags in ([],['-DMOCK_GRAPHICS']):
        exe=Path(d)/'post'
        subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined',*flags,str(root/'tests/test_highfps_post.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
