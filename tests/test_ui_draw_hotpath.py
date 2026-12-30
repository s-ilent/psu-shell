"""Test the actual UI draw-site lookup and vertex-copy kernels."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import re
import subprocess
import tempfile
from source_slice import u32_array_declaration

root = _REPO_ROOT
profile = (root/'profiles/aoti_offline.h').read_text()
config = (root/'modules/profile_config.inc').read_text()
geometry = (root/'modules/geometry_policy.inc').read_text()
render = (root/'modules/render_hooks.inc').read_text()
projects = (root/'modules/projects.inc').read_text()
installer = (root/'features/ui_install.inc').read_text()
values = dict(re.findall(r'^#define (PSU_\w+) (0x[0-9a-fA-F]+)\s*$', profile, re.M))
sites = []
for name in ('raw_sites', 'root_sites'):
    body = re.search(r'\{([^}]+)\}', u32_array_declaration(config, name))[1]
    keys = [v.strip() for v in body.split(',') if v.strip()]
    v = [int(values[k], 16) for k in keys]
    assert all(a < b for a, b in zip(v, v[1:])), name
    sites.append('static const u32 '+name+'[]={'+','.join(hex(a) for a in v)+'};\n')
render, projects, installer = (re.sub(r'\s+', '', s) for s in (render, projects, installer))
assert 'ui_site_index(raw_sites,COUNT(raw_sites),site)' in render
assert 'ui_site_index(root_sites,COUNT(root_sites),site)' in projects
assert 'ui_sites_sorted(raw_sites,COUNT(raw_sites))' in installer
assert 'ui_sites_sorted(root_sites,COUNT(root_sites))' in installer
assert render.count('ui_copy_submission(copy,src,count,stride,transform,dx,dy,') == 2
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p/'sites.inc').write_text(''.join(sites))
    (p/'site.inc').write_text(config[config.index('/* Both UI draw inventories'):])
    (p/'geometry.inc').write_text(geometry[geometry.index('static float map_axis'):geometry.index('static const u32 menu_outer')])
    for flags in [['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'test'
        subprocess.run(flags+['-I',str(root),'-I',str(p),str(root/'tests/test_ui_draw_hotpath.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
