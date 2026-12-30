from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'lod_world'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined',str(root/'tests/test_lod_world.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
    record=Path(d)/'lod_record_predict'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(root/'tests/test_lod_record_predict.c'),'-o',str(record)],check=True)
    subprocess.run([str(record)],check=True)
