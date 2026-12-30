from _repo import ROOT as _REPO_ROOT
import pathlib, subprocess, tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    exe=pathlib.Path(d)/"test"
    subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-fno-sanitize-recover=all",str(root/"tests/test_csd_receipt.c"),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
