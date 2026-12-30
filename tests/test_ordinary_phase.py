from _repo import ROOT as _REPO_ROOT
import pathlib, subprocess, tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    out=pathlib.Path(d)/'test'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-I',str(root/'modules/highfps'),str(root/'tests/test_ordinary_phase.c'),'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
