from _repo import ROOT as _REPO_ROOT
from check_patch_claims import claims, overlaps
from pathlib import Path
import tempfile

root = _REPO_ROOT
base = list(claims(root / 'evidence/patch-claims-aoti-offline.csv'))
assert {r[2] for r in base} == {'ui', 'turbo'}
assert not list(overlaps(base))
for a, b in [(0, 1), (1, 4), (2, 3), (4, 6)]:
    r = (a, b, 'a', 'a')
    s = (1, 4, 'b', 'b')
    assert bool(list(overlaps([r, s]))) == (a < 4 and 1 < b)
with tempfile.TemporaryDirectory() as d:
    p = Path(d) / 'other.csv'
    # Deliberately overlap one actual claim, regardless of its address or
    # the number of claims in the current inventory.
    p.write_text(f'feature,va,length,original_hex\nfps,0x{base[0][0]:X},1,00\n')
    assert len(list(overlaps(base + list(claims(p))))) == 1
print(f'{len(base)} current claims; adjacency and cross-feature conflict checks PASS')
all_claims = list(claims(root / 'evidence/patch-claims-aoti-offline-all.csv'))
assert {r[2] for r in all_claims} == {'ui', 'turbo', 'render_lifecycle', 'input_lifecycle'}
assert not list(overlaps(all_claims))
assert {r[:3] for r in base} <= {r[:3] for r in all_claims}
print(f'{len(all_claims)} opt-in claims; owner coverage and base subset PASS')
scene = list(claims(root / 'evidence/patch-claims-scene-camera.csv'))
assert scene and not list(overlaps(scene + all_claims))
print(f'{len(scene)} optional scene camera claims disjoint from default/all UI claims PASS')
