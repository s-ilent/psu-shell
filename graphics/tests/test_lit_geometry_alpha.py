"""Check the shared alpha equation; this is not HLSL compilation."""
from pathlib import Path
import sys
import numpy as np

rng = np.random.default_rng(20261212)
values = rng.uniform(-.25, 1.25, (4, 4096))
diffuse, tex, layer, third = values
sat = lambda x: np.clip(x, 0, 1)

def op(code, a, b, t):
    if code == 2: return a
    if code == 3: return b
    if code == 4: return a*b
    if code == 7: return a+b
    if code == 10: return a-b
    if code == 11: return a+b*(1-a)
    return b+(a-b)*t

checks = 0
for mode in range(4):
    # Legacy full lighting path obtains alpha independently of its RGB result.
    old = sat(diffuse)*tex if mode in (0, 2) else layer+tex*(1-layer) if mode == 1 else tex
    geometry_layer = layer if mode == 1 else np.zeros_like(layer)
    new = sat(diffuse)*tex if mode in (0, 2) else geometry_layer+tex*(1-geometry_layer) if mode == 1 else tex
    assert np.array_equal(old, new)
    for code in (2, 3, 4, 7, 10, 11, 13):
        for a in range(3):
            for b in range(3):
                source = [sat(diffuse), sat(old), third]
                expected = sat(op(code, source[a], source[b], third))
                needs_third = code == 13 or (code != 3 and a == 2) or (code != 2 and b == 2)
                t = third if needs_third else np.zeros_like(third)
                source = [sat(diffuse), sat(new), t]
                actual = sat(op(code, source[a], source[b], t))
                assert np.array_equal(expected, actual)
                assert np.array_equal(expected >= .999999, actual >= .999999)
                checks += actual.size

root = Path(__file__).resolve().parents[1]
if (root / 'shaders/materials/legacy_lit_ps.hlsl').exists():
    src = (root / 'shaders/materials/legacy_lit_ps.hlsl').read_text()
    sys.path.insert(0, str(root / 'tools'))
    from embed_bloom import generate
    embed = root / 'modules/legacy_lit_ps_source.inc'
    assert embed.read_bytes() == generate(root)[embed]
    body = src.split('float4 LitGeometryPS(', 1)[1].split('\n}', 1)[0]
    assert 'SampleLitInputs(uv,true).alpha' in body and 'EncodeLitGeometry' in body
    for name in ('LitAOReplacePS', 'LitMaterialAOReplacePS'):
        body = src.split('float4 '+name+'(', 1)[1].split('\n}', 1)[0]
        assert body.index('clip(float4(saturate(sampled.alpha)') < body.index('AOAt(')
    assert all('clip(float4(' in line for line in src.splitlines() if 'clip(' in line)
    print('Embedded shader parity, explicit TEXKILL lanes and geometry/alpha-first entry contracts PASS')
print(f'{checks:,} scalar alpha and cutout equivalence comparisons PASS')
