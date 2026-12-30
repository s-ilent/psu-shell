"""Exercise the actual shared fit, vertex-copy and radar kernels."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
g = (root/'modules/geometry_policy.inc').read_text()
r = (root/'modules/radar.inc').read_text()
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p/'geometry.inc').write_text(g[g.index('static float map_axis'):g.index('static const u32 menu_outer')])
    (p/'radar.inc').write_text(r[r.index('static int radar_delta'):r.index('static int radar_scale_large_projection')])
    for flags in [['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'test'
        subprocess.run(flags+['-I',str(root),'-I',str(p),str(root/'tests/test_ui_aspect.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
