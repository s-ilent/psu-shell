"""Check pinned real-font variant identity and fail-closed target validation."""
import argparse
from pathlib import Path
from fontTools.ttLib import TTFont
from calibrate_alignment import sha, FONT_SHA
from rodin_variants import VARIANTS, resolve_variants

def test(path):
    if sha(path.read_bytes()) != FONT_SHA:
        raise ValueError('expected pinned Rodin font')
    font = TTFont(path)
    assert resolve_variants(font) == {k:v[2] for k,v in VARIANTS.items()}
    for k,(method,source,target) in list(VARIANTS.items()):
        old = VARIANTS[k]
        VARIANTS[k] = (method,source,'nonexistent')
        try:
            try: resolve_variants(font)
            except ValueError: pass
            else: raise AssertionError(k)
        finally:
            VARIANTS[k] = old
    print('6 real substitutions; 6 altered target rejection tests PASS')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('font',type=Path)
    test(p.parse_args().font)
