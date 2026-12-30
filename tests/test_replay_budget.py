from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'budget'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(root/'tests/test_replay_budget.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
    wait=Path(d)/'wait'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(root/'tests/test_replay_wait.c'),'-o',str(wait)],check=True)
    subprocess.run([str(wait)],check=True)
    subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/O2','/GS-','/Zl','/WX','/TC',str(root/'tests/test_replay_wait_abi.c'),'/Fo'+str(Path(d)/'wait_abi.obj')],check=True)
