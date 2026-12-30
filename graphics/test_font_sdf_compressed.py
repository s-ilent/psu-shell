"""Host decoder, loader and ASCII pinned-cache tests; optional real pack pair."""
import subprocess,sys,tempfile
from pathlib import Path
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as d:
    for name in ('compressed','ascii'):
        exe=Path(d)/name
        subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(root/'modules'),str(root/'tests'/f'font_sdf_{name}_test.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe),*(sys.argv[1:] if name=='compressed' else [])],check=True)
