from _repo import ROOT as _REPO_ROOT
import pathlib, subprocess, tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    for src in ('tests/test_camera_scope.c','tests/test_ordinary_camera.c'):
        out=pathlib.Path(d)/'test'
        subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Wno-int-to-pointer-cast','-Wno-pointer-to-int-cast','-I',str(root/'modules/highfps'),str(root/src),'-o',str(out)],check=True)
        subprocess.run([str(out)],check=True)
