"""Convert an approved outline-bake manifest to a bounded PSUSDF1/2 runtime pack."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from collections import defaultdict
from io import BytesIO
from PIL import Image

MAGIC = b'PSUSDF1\0'
NATIVE_MAGIC = b'PSUSDF2\0'
TILE = 80
MAX_KEYS = 20000


def pack(manifest, output):
    manifest, output = Path(manifest), Path(output)
    raw = json.loads(manifest.read_text(encoding='utf-8'))
    if raw.get('schema_version') != 1 or raw.get('encoding') != {'cell_size': 20, 'tile_size': 80, 'distance_range_native': 4, 'positive_inside': True}:
        raise ValueError('unsupported bake schema or encoding')
    lookup = raw.get('lookup', 'native-alpha-sha256')
    if lookup not in ('native-alpha-sha256', 'native-mode0-v2'):
        raise ValueError('unknown glyph lookup format')
    native = lookup == 'native-mode0-v2'
    pages = []
    for page in raw['pages']:
        name = page['filename']
        if not isinstance(name, str) or Path(name).name != name or '/' in name or '\\' in name:
            raise ValueError('page must be a sibling PNG')
        data = (manifest.parent / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != page['sha256'].lower():
            raise ValueError('page digest mismatch')
        with Image.open(BytesIO(data)) as image:
            if image.format != 'PNG' or image.mode != 'L' or image.size != (page['width'], page['height']) or not all(0 < x <= 2048 for x in image.size):
                raise ValueError('page must be exact grayscale PNG, <=2048')
            pages.append(image.copy())
    # All records, including missing/ambiguous ones, participate in collision rejection.
    groups = defaultdict(list)
    seen = set()
    native_keys = set()
    for glyph in raw['glyphs']:
        identity = tuple(glyph[k] for k in ('native_font_id', 'native_glyph_id', 'variant'))
        if identity in seen:
            raise ValueError('duplicate native identity')
        seen.add(identity)
        if native:
            # Version 2 scope is the single verified 16-row mode-0 source.
            font, row, mode = identity
            key, width = glyph['native_key'], glyph['native_width']
            if (any(type(v) is not int for v in (font,row,mode,key,width)) or
                font != 0 or mode != 0 or not 0 <= row < MAX_KEYS or
                not 0x20 <= key <= 0xffff or not 0 <= width <= 255):
                raise ValueError('invalid mode-0 native identity')
            if key in native_keys:
                raise ValueError('duplicate native character key')
            native_keys.add(key)
            if glyph['status'] != 'matched':
                continue
            digest = glyph.get('native_bitmap_sha256')
            if not isinstance(digest, str) or len(digest) != 64 or any(c not in '0123456789abcdefABCDEF' for c in digest):
                raise ValueError('missing or invalid 64-byte native record digest')
            lookup_key = struct.pack('>BBHI',mode,width,key,row) + bytes.fromhex(digest)[:24]
        else:
            digest = glyph.get('native_alpha_sha256')
            # Hash-only runtime cannot prove uniqueness without a complete inventory.
            if digest is None:
                raise ValueError('complete native alpha digest inventory required for hash-only runtime')
            if not isinstance(digest, str) or len(digest) != 64 or any(c not in '0123456789abcdefABCDEF' for c in digest):
                raise ValueError('invalid glyph digest')
            lookup_key = bytes.fromhex(digest)
        tile = None
        if glyph['status'] == 'matched':
            p = glyph['page']; rect = glyph['rect']
            if type(p) is not int or not 0 <= p < len(pages) or len(rect) != 4 or any(type(v) is not int for v in rect):
                raise ValueError('invalid tile index/rectangle')
            x, y, w, h = rect
            if w != TILE or h != TILE or x < 0 or y < 0 or x+w > pages[p].width or y+h > pages[p].height:
                raise ValueError('invalid tile bounds')
            tile = pages[p].crop((x,y,x+w,y+h)).tobytes()
        groups[lookup_key].append(tile)
    accepted = [(key, tiles[0]) for key, tiles in sorted(groups.items()) if tiles[0] is not None and all(t == tiles[0] for t in tiles)]
    if not 0 < len(accepted) <= MAX_KEYS:
        raise ValueError('no usable tiles or too many keys')
    # Write only after all validation, then atomically replace the output.
    temp = output.with_name(output.name + '.tmp')
    with temp.open('wb') as f:
        f.write(struct.pack('<8sII', NATIVE_MAGIC if native else MAGIC, len(accepted), TILE*TILE))
        for key, _ in accepted:
            f.write(key)
        for _, tile in accepted:
            f.write(tile)
    temp.replace(output)
    return {'native_records': len(seen), 'accepted_keys': len(accepted), 'rejected_keys': (len(seen) if native else len(groups))-len(accepted), 'sha256': hashlib.sha256(output.read_bytes()).hexdigest()}


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('manifest', type=Path)
    p.add_argument('output', type=Path)
    args = p.parse_args()
    print(json.dumps(pack(args.manifest, args.output), sort_keys=True))
