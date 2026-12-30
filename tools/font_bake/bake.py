#!/usr/bin/env python3
"""Local-only SDF baking for the statically recovered PSU 16x16 font layout.

Inputs are extracted original archive members, not bundled with this tool.
Requires numpy, scipy and Pillow. Does not patch or execute the game.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import numpy as np
from scipy.ndimage import map_coordinates, distance_transform_edt
from PIL import Image


NATIVE_SIZE = 16
FALLBACK_INDEX = 0x276


def decode_bitmap(raw):
    """64-byte source: 16 rows, 4 bytes/row, MSB-first coverage."""
    if len(raw) != 64:
        raise ValueError('expected a 64-byte 16x16 bitmap')
    return ((np.frombuffer(raw, dtype=np.uint8)[:, None] >>
             np.array([6, 4, 2, 0], dtype=np.uint8)) & 3).reshape(16, 16) * 85


def upload_width(metric):
    """Native writer copies whole four-pixel groups, width=min(metric+1,16)."""
    return ((min(metric + 1, 16) + 3) // 4) * 4


def parse_members(metrics, bitmaps, mapping=None):
    if not metrics or len(metrics) % 3:
        raise ValueError('sega.bin must contain complete 3-byte records')
    if len(bitmaps) % 64 or len(bitmaps) // 64 != len(metrics) // 3:
        raise ValueError('unsupported bitmap stride/count: expected one 64-byte glyph per metric row')
    entries = list(struct.iter_unpack('>HB', metrics))
    if any(a[0] >= b[0] for a, b in zip(entries, entries[1:])):
        raise ValueError('expected strictly increasing native 16-bit character keys')
    # Preserve the raw key. The sjis2uni table is a distinct input conversion.
    # Never re-encode the font keys via a host codec.
    if mapping is not None:
        if len(mapping) % 4:
            raise ValueError('sjis2uni.bin must contain complete 4-byte pairs')
        pairs = list(struct.iter_unpack('<HH', mapping))
        if any(a[0] >= b[0] for a, b in zip(pairs, pairs[1:])):
            raise ValueError('expected strictly increasing conversion keys')
    else:
        pairs = None
    return entries, pairs


def make_sdf(mask, scale, spread):
    """Distance to a sampled bilinear 0.5 contour; positive inside.

    EDT on the upsampled mask approximates contour distances. Half a sample
    offsets the distance to the boundary. Padding is in native pixels.
    This reconstructs the bitmap, not an unavailable vector outline.
    """
    pad = spread + 1
    source = np.pad(mask.astype(np.float32) / 255, pad)
    size = source.shape[0] * scale
    xy = (np.arange(size, dtype=np.float32) + .5) / scale - .5
    yy, xx = np.meshgrid(xy, xy, indexing='ij')
    coverage = map_coordinates(source, [yy, xx], order=1, mode='constant', cval=0, prefilter=False)
    inside = coverage >= .5
    if not inside.any():
        return np.zeros((size, size), dtype=np.uint8)
    d = np.where(inside, distance_transform_edt(inside) - .5,
                 .5 - distance_transform_edt(~inside)) / scale
    return np.rint(np.clip(.5 + d / (2 * spread), 0, 1) * 255).astype(np.uint8)


def glyph_distance(mask, scale, spread):
    """Keep low-coverage-only glyphs visible without treating opacity as shape.

    Ordinary glyphs retain the original 0.5 contour. For a glyph with no
    sample reaching 0.5 but some nonzero samples, reconstruct its shape at
    normalized coverage and return the original maximum as a separate alpha.
    The renderer must multiply reconstructed coverage by opacity / 255.
    """
    peak = int(mask.max())
    if 0 < peak < 128:
        normalized = np.rint(mask.astype(np.float32) * (255.0 / peak)).astype(np.uint8)
        return make_sdf(normalized, scale, spread), peak
    return make_sdf(mask, scale, spread), 255


def bake(metrics, bitmaps, mapping, output, scale=4, spread=4, page_size=1024):
    entries, pairs = parse_members(metrics, bitmaps, mapping)
    if scale not in (2, 4, 8) or not 1 <= spread <= 8:
        raise ValueError('scale must be 2, 4 or 8 and spread 1..8 native pixels')
    if page_size not in (512, 1024, 2048, 4096):
        raise ValueError('unsupported page size')
    pad = spread + 1
    cell = (16 + 2 * pad) * scale
    cols = page_size // cell
    if not cols:
        raise ValueError('cell does not fit page')
    # Refuse an existing directory: avoid leaving stale pages mixed in.
    output = Path(output)
    output.mkdir(parents=True, exist_ok=False)
    page = np.zeros((page_size, page_size), dtype=np.uint8)
    pages, glyphs = [], []
    per_page = cols * cols
    for i, (key, metric) in enumerate(entries):
        page_index, slot = divmod(i, per_page)
        y, x = (slot // cols) * cell, (slot % cols) * cell
        mask = decode_bitmap(bitmaps[i*64:(i+1)*64])
        # The native upload writes only whole four-pixel groups. Zero the
        # unuploaded columns rather than turning unrelated source bits into ink.
        mask[:, upload_width(metric):] = 0
        distance, opacity = glyph_distance(mask, scale, spread)
        page[y:y+cell, x:x+cell] = distance
        glyphs.append({'index': i, 'native_key': key, 'native_width': metric,
                       'native_uploaded_width': upload_width(metric), 'opacity_u8': opacity, 'page': page_index,
                       'cell_xywh': [x, y, cell, cell],
                       'source_xywh': [x+pad*scale, y+pad*scale, 16*scale, 16*scale]})
        if slot == per_page-1 or i == len(entries)-1:
            name = f'page-{page_index:04d}.png'
            Image.fromarray(page, mode='L').save(output/name)
            pages.append(name)
            page.fill(0)
    manifest = {'schema': 2, 'profile': 'aoti-font-16x16-2bpp-tight',
                'source_sha256': {'sega.bin': hashlib.sha256(metrics).hexdigest(),
                                  'segafon.bin': hashlib.sha256(bitmaps).hexdigest()},
                'native_size': 16, 'scale': scale, 'spread_native_px': spread,
                'pad_native_px': pad, 'page_size': page_size, 'pages': pages,
                'encoding': 'linear R8; 0.5 edge; positive inside',
                'coverage': 'reconstructed coverage multiplied by glyph opacity_u8 / 255',
                'native_fallback_index': FALLBACK_INDEX if len(entries)>FALLBACK_INDEX else None,
                'glyphs': glyphs}
    if mapping is not None:
        manifest['source_sha256']['sjis2uni.bin'] = hashlib.sha256(mapping).hexdigest()
        manifest['input_conversion_pairs'] = pairs
    (output/'manifest.json').write_text(json.dumps(manifest, indent=2)+'\n', encoding='utf-8')
    return manifest


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--metrics', required=True, type=Path, help='extracted sega.bin')
    p.add_argument('--bitmaps', required=True, type=Path, help='extracted segafon.bin')
    p.add_argument('--mapping', type=Path, help='optional extracted sjis2uni.bin')
    p.add_argument('--out', required=True, type=Path, help='new local output directory')
    p.add_argument('--scale', type=int, default=4)
    p.add_argument('--spread', type=int, default=4)
    p.add_argument('--page-size', type=int, default=1024)
    a = p.parse_args()
    try:
        r = bake(a.metrics.read_bytes(), a.bitmaps.read_bytes(),
                 a.mapping.read_bytes() if a.mapping else None,
                 a.out, a.scale, a.spread, a.page_size)
    except (ValueError, OSError) as e:
        p.error(str(e))
    print(f'{len(r["glyphs"])} glyph records; {len(r["pages"])} SDF pages')


if __name__ == '__main__':
    main()
