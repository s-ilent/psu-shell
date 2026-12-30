from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    for name in ('test_material_curve','test_material_prepared','test_material_curve_pipeline'):
        exe=Path(d)/name
        subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-Wno-int-to-pointer-cast',str(root/'tests'/(name+'.c')),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
