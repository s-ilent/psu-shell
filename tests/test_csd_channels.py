from _repo import ROOT as _REPO_ROOT
import pathlib, subprocess, tempfile
root = _REPO_ROOT
with tempfile.TemporaryDirectory() as tmp:
    for src in ("tests/test_csd_channels.c", "tests/test_csd_cast_sample.c"):
        exe = pathlib.Path(tmp) / "csd"
        subprocess.run(["clang", "-std=c11", "-O1", "-g", "-fsanitize=address,undefined",
                        "-fno-sanitize-recover=all", str(root / src), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
