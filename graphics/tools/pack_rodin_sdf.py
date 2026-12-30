#!/usr/bin/env python3
"""Convert schema-3 padded vector SDF pages to PSUSDF3 using native identities.

The extracted original members remain local and are never copied into the pack.
Only keys, metric row/width and truncated bitmap digests identify native tiles.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from PIL import Image

MAGIC = b'PSUSDF3\0'
TILE = 112
MAX_KEYS = 20000


def pack(manifest, metrics, bitmaps, output):
    manifest, metrics, bitmaps, output = map(Path, (manifest, metrics, bitmaps, output))
    m = json.loads(manifest.read_text(encoding='utf-8'))
    profile = {'schema': 3, 'profile': 'aoti-vector-outline', 'scale': 4,
               'spread_native_px': 2, 'pad_native_px': 6, 'em_native_px': 16,
               'page_size': 2048, 'encoding': 'linear R8; 0.5 edge; positive inside'}
    if any(m.get(k) != v for k, v in profile.items()):
        raise ValueError('unsupported vector bake profile')
    raw, masks = metrics.read_bytes(), bitmaps.read_bytes()
    if len(raw) % 3 or hashlib.sha256(raw).hexdigest() != m.get('metrics_sha256'):
        raise ValueError('native metrics fingerprint mismatch')
    rows = list(struct.iter_unpack('>HB', raw))
    if not 0 < len(rows) <= MAX_KEYS or len(masks) != len(rows)*64 or len(m['glyphs']) != len(rows):
        raise ValueError('native row count or bitmap stride mismatch')
    if any(k < 0x20 or not 1 <= w <= 16 for k,w in rows) or any(a[0] >= b[0] for a,b in zip(rows,rows[1:])):
        raise ValueError('unsupported native keys or widths')
    pages = []
    if not 0 < len(m['pages']) <= (MAX_KEYS + 323)//324:
        raise ValueError('invalid page count')
    for name in m['pages']:
        if not isinstance(name,str) or Path(name).name != name or '/' in name or '\\' in name:
            raise ValueError('page must be a sibling PNG')
        with Image.open(manifest.parent / name) as im:
            if im.format != 'PNG' or im.mode != 'L' or im.size != (2048,2048):
                raise ValueError('invalid R8 atlas page')
            pages.append(im.copy())
    tiles=[]; seen=set()
    for i,((key,width),g) in enumerate(zip(rows,m['glyphs'])):
        if type(g.get('index')) is not int or g['index'] != i or g.get('kind') not in ('sdf','blank','native-fallback'):
            raise ValueError('invalid native row identity')
        if g['kind'] != 'sdf': continue
        if 0xe000 <= key <= 0xf8ff:
            raise ValueError('private-use symbol must remain native')
        p = g['page']; rect = g['cell_xywh']
        if type(p) is not int or not 0 <= p < len(pages) or len(rect)!=4 or any(type(v) is not int for v in rect):
            raise ValueError('invalid atlas rectangle')
        x,y,w,h=rect
        if w!=TILE or h!=TILE or x<0 or y<0 or x%TILE or y%TILE or x+w>2048 or y+h>2048 or (p,x,y) in seen:
            raise ValueError('invalid or overlapping padded cell')
        seen.add((p,x,y))
        if g['plane_xywh']!=[-6,-6,28,28] or g['source_xywh']!=[x+24,y+24,64,64]:
            raise ValueError('unexpected source or plane geometry')
        tile=pages[p].crop((x,y,x+w,y+h)).tobytes()
        if max(tile)<128 or any(tile[:TILE]) or any(tile[-TILE:]) or any(tile[::TILE]) or any(tile[TILE-1::TILE]):
            raise ValueError('empty outline or nonzero padded cell border')
        digest=hashlib.sha256(masks[i*64:(i+1)*64]).digest()[:24]
        tiles.append((struct.pack('>BBHI',0,width,key,i)+digest,tile))
    if not tiles: raise ValueError('no matched tiles')
    tiles.sort(key=lambda a:a[0])
    temp=output.with_name(output.name+'.tmp')
    with temp.open('wb') as f:
        f.write(struct.pack('<8sII',MAGIC,len(tiles),TILE*TILE))
        for key,_ in tiles: f.write(key)
        for _,tile in tiles: f.write(tile)
    temp.replace(output)
    return {'rows':len(rows),'matched':len(tiles),'native':len(rows)-len(tiles),'bytes':output.stat().st_size,'sha256':hashlib.sha256(output.read_bytes()).hexdigest()}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('manifest','metrics','bitmaps','output'): p.add_argument(k,type=Path)
    a=p.parse_args();print(json.dumps(pack(a.manifest,a.metrics,a.bitmaps,a.output),sort_keys=True))
