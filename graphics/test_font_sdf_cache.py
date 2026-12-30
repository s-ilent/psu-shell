"""Exercise the real SDF cache format selection and tile upload helpers."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as d:
    out=Path(d)/'test'
    subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(root/'modules'),str(root/'tests/font_sdf_cache_test.c'),'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
