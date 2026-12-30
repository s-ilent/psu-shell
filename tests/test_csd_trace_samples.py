"""Test the exact CSD diagnostic wrapper using the shared sampler."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess
import tempfile

root = _REPO_ROOT
source = (root/'modules/projects.inc').read_text()
sampler = source[source.index('/* CSD diagnostics use'):source.index('static u32 root_index')]
draw = (root/'modules/render_hooks.inc').read_text()
draw = draw[draw.index('static void __cdecl hook_vertices'):draw.index('static __declspec(noinline) u32 __cdecl log_mode')]
draw = ''.join(draw.split())
assert draw.count('sample=csd_sample_take(') == 1
assert draw.index('if(!vertices||!count||count>16384') < draw.index('sample=csd_sample_take(')
assert 'if(sample||transform||' in draw and 'if(sample){charline[520]' in draw
assert 'SampleKey' not in draw and 'sample->' not in draw
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p/'sampler.inc').write_text(sampler)
    for flags in [['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'test'
        subprocess.run(flags+['-I',str(root),'-I',str(p),str(root/'tests/test_csd_trace_samples.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
