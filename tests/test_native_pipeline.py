"""Host-only mock native pipeline test; no game code execution."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess, tempfile
ROOT=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'native_pipeline'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-Wno-int-to-pointer-cast','-Wno-pointer-to-int-cast',str(ROOT/'tests/test_native_pipeline.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
    parity=Path(d)/'native_parity'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(ROOT/'tests/test_native_parity.c'),'-o',str(parity)],check=True)
    subprocess.run([str(parity)],check=True)
    model=Path(d)/'model_preparation'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(ROOT/'tests/test_model_preparation.c'),'-lm','-o',str(model)],check=True)
    subprocess.run([str(model)],check=True)
    lod=Path(d)/'lod_pose_cache'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(ROOT/'tests/test_lod_pose_cache.c'),'-lm','-o',str(lod)],check=True)
    subprocess.run([str(lod)],check=True)
    lookup=Path(d)/'model_lookup'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(ROOT/'tests/test_model_lookup.c'),'-o',str(lookup)],check=True)
    subprocess.run([str(lookup)],check=True)
    actor=Path(d)/'actor_lookup'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(ROOT/'tests/test_actor_lookup.c'),'-o',str(actor)],check=True)
    subprocess.run([str(actor)],check=True)
    logs=Path(d)/'log_batch'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(ROOT/'tests/test_log_batch.c'),'-o',str(logs)],check=True)
    subprocess.run([str(logs)],check=True)
