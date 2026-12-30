#!/usr/bin/env python3
from _repo import ROOT as _REPO_ROOT
import pathlib
import subprocess
import tempfile

root = _REPO_ROOT
with tempfile.TemporaryDirectory() as tmp:
    exe = pathlib.Path(tmp) / "csd_clock"
    subprocess.run(["cc", "-std=c11", "-O1", "-g", "-fsanitize=address,undefined",
                    "-fno-omit-frame-pointer", str(root / "tests/test_csd_clock.c"),
                    "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
