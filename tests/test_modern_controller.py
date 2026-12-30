"""Compile actual D01 source with mock SDL and the x86 MSVC target."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile,json,sys,re
root=_REPO_ROOT
rows=json.loads((root/"evidence/input-direct-aoti-offline.json").read_text())["sites"]
source=(root/"features/input_install.inc").read_text()
guards=re.findall(r"\{\s*(0x[0-9a-f]+)\s*,\s*(\d+)\s*,\s*\{([^}]+)\}\s*\}\s*,\s*/\*\s*([a-z0-9_]+)\s*\*/",source)
assert [(va,int(n),bytes(int(x,16) for x in b.split(",")).hex(),name) for va,n,b,name in guards]==[(r["va"],r["length"],r["original_hex"],r["name"]) for r in rows if not r["patch"]]
if len(sys.argv)>1:
    from inspect_build import PE
    for exe in sys.argv[1:]:
        pe=PE(exe)
        for r in rows:assert pe.read(int(r["va"],16),r["length"])==bytes.fromhex(r["original_hex"]),r["name"]
print(f"{len(rows)} read-only native dependencies; {len(sys.argv)-1} executable comparisons")
with tempfile.TemporaryDirectory() as d:
    p=Path(d)
    for test in ("ca_host","ca_lifecycle","ca_fusion","mc_startup","mc_mapping"):
        subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(root/f"tests/{test}.c"),"-o",str(p/test)],check=True)
        subprocess.run([str(p/test)],check=True)
    subprocess.run(["clang-cl","--target=i686-pc-windows-msvc","/nologo","/c","/O2","/GS-","/TC","/Zl",str(root/"tests/ca_x86.c"),"/Fo"+str(p/"ca_x86.obj")],check=True)
    # Compile and link the actual production translation unit, not another
    # unity copy of the direct controller. No game addresses are executed here.
    subprocess.run(["clang-cl","--target=i686-pc-windows-msvc","/nologo","/c","/O2","/GS-","/TC","/Zl",str(root/"modules/controller_direct.c"),"/Fo"+str(p/"controller_direct.obj")],check=True)
    subprocess.run(["lld-link","/lib","/machine:x86","/def:"+str(root/"profiles/kernel32-x86.def"),"/out:"+str(p/"kernel32.lib")],check=True)
    subprocess.run(["lld-link","/nologo","/dll","/noentry","/machine:x86","/nodefaultlib","/export:test_init","/export:test_update","/export:test_shutdown","/export:test_rumble","/out:"+str(p/"controller-boundary.dll"),str(p/"ca_x86.obj"),str(p/"controller_direct.obj"),str(p/"kernel32.lib")],check=True)
    subprocess.run(["clang-cl","--target=i686-pc-windows-msvc","/nologo","/c","/O2","/GS-","/TC","/Zl",str(root/"tests/profiles_x86.c"),"/Fo"+str(p/"profiles_x86.obj")],check=True)
print("Production controller x86 boundary independently compiled and linked; no game execution")

subprocess.run([sys.executable,str(root/"tests/test_sdl_package.py")],check=True)
