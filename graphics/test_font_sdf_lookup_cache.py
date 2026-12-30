"""Native identity memoization; optional real extracted metrics/bitmaps/pack."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess,sys
root=Path(__file__).resolve().parent
with TemporaryDirectory() as d:
    exe=Path(d)/'lookup'
    subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(root/'modules'),str(root/'tests/font_sdf_lookup_cache_test.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe),*sys.argv[1:]],check=True)
    # Compile the actual runtime guard body, not a duplicate of its policy.
    source=(root/'modules'/'graphics_font_sdf.inc').read_text()
    start=source.index('#define FS_CHANGED_CONST')
    (Path(d)/'font_sdf_begin_actual.inc').write_text(source[start:])
    exe=Path(d)/'gate'
    subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',d,str(root/'tests/font_sdf_early_gate_test.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
