"""Host regression for the shared UI coordinate primitive."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess
import tempfile

root = _REPO_ROOT
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'test_ui_affine'
    subprocess.run(['cc', '-std=c99', '-O2', '-Wall', '-Wextra', '-Werror', '-Wno-unused-function',
                    str(root / 'tests/test_ui_affine.c'), '-lm', '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
