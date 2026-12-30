"""Host-only native draw identity and clock continuity regression."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess, tempfile
ROOT=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'native_draw'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined',str(ROOT/'tests/test_native_draw.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
