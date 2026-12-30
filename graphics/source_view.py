"""Expand local source fragments and profile constants for historical host-side tests."""
import re
from pathlib import Path
ROOT=Path(__file__).resolve().parent
def source(profile=None):
    path=Path(profile) if profile else ROOT/'profiles/aoti_offline.h'
    vals=dict(re.findall(r'^#define (PSU_\w+) (0x[0-9a-fA-F]+|\{[^}]+\})$',path.read_text(),re.M))
    def expand(p):
        return re.sub(r'^#include "(modules/[^"\n]+)"\n',lambda m:expand(ROOT/m[1]),p.read_text(),flags=re.M)
    return re.sub(r'\bPSU_\w+\b',lambda m:vals.get(m[0],m[0]),expand(ROOT/'trace.c'))
