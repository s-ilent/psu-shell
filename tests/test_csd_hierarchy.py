from _repo import ROOT as _REPO_ROOT
import pathlib, subprocess, tempfile
root = _REPO_ROOT
with tempfile.TemporaryDirectory() as tmp:
    exe = pathlib.Path(tmp) / "hierarchy"
    subprocess.run(["clang","-std=c11","-O1","-g","-fsanitize=address,undefined","-fno-sanitize-recover=all",str(root/"tests/test_csd_hierarchy.c"),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
