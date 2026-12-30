from _repo import ROOT as _REPO_ROOT
import pathlib, subprocess, tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    out=pathlib.Path(d)/'test'
    subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-ffp-contract=off',str(root/'tests/test_material_bezier.c'),'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
