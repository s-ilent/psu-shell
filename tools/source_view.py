"""Expand local source fragments and profile constants for historical host-side tests."""
import re
from pathlib import Path
from profile_reader import literal_defines
ROOT=Path(__file__).resolve().parents[1]
def source(profile=None):
    path=Path(profile) if profile else ROOT/'profiles/aoti_offline.h'
    vals=literal_defines(path.read_text())
    def expand(p):
        return re.sub(r'^#include "((?:modules|core|features)/[^"\n]+)"\n',lambda m:expand(ROOT/m[1]),p.read_text(),flags=re.M)
    return re.sub(r'\bPSU_\w+\b',lambda m:vals.get(m[0],m[0]),expand(ROOT/'trace.c'))
