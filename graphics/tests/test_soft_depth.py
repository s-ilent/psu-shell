"""Check exact embedded soft-particle entries and raw D3D perspective-depth conversion."""
from pathlib import Path
import json
import math

root = Path(__file__).resolve().parents[1]
def unpack(name):
    return ''.join(json.loads(line.rstrip(';')) for line in (root/'modules'/name).read_text().splitlines() if line.startswith('"'))
def entry(s):
    start = s.index('float4 LitSoftPS(')
    return s[start:s.index('\n}', start)+2]
soft = (root/'shaders/materials/soft_particles.hlsl').read_text()
lit = (root/'shaders/materials/legacy_lit_ps.hlsl').read_text()
assert unpack('soft_particles_source.inc') == soft
assert entry(unpack('legacy_lit_ps_source.inc')) == entry(lit)
assert 'Grid.z/min(g.r-Grid.w,-1e-8)' in soft
assert 'AOPolicy.z/min(g.r-AOPolicy.w,-1e-8)' in entry(lit)
assert 'g.r<1&&g.r>=0' in soft and 'g.r<1&&g.r>=0' in entry(lit)
count = 0
for near in (.01,.1,1,10):
    for far in (100,1000,10000):
        a = -near*far/(far-near)
        b = far/(far-near)
        for i in range(1000):
            z = near * (far/near)**(i/1000)
            raw = b+a/z
            recovered = a/min(raw-b,-1e-8)
            assert math.isclose(recovered,z,rel_tol=1e-8)
            count += 1
print(f'{count} perspective conversion cases and canonical/embedded entry parity PASS')
