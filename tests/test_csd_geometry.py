from _repo import ROOT as _REPO_ROOT
import pathlib, subprocess, tempfile
root = _REPO_ROOT
with tempfile.TemporaryDirectory() as tmp:
    exe = pathlib.Path(tmp) / "csd_geometry"
    subprocess.run(["clang", "-std=c11", "-O1", "-g", "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=all", str(root / "tests/test_csd_geometry.c"), "-lm", "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
