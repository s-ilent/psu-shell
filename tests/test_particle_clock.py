from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'particle_clock'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined',str(root/'tests/test_particle_clock.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
