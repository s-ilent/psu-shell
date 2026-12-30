from _repo import ROOT as _REPO_ROOT
import pathlib, subprocess, tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    for src, extra in (("tests/test_csd_attachment.c", []), ("tests/test_csd_attachment_live.c", ["-fno-pie","-no-pie","-Wno-int-to-pointer-cast","-Wno-pointer-to-int-cast"])):
        exe=pathlib.Path(d)/"test"
        subprocess.run(["clang","-std=c11","-O1","-g","-fsanitize=address,undefined","-fno-sanitize-recover=all",*extra,str(root/src),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
