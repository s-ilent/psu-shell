#!/usr/bin/env python3
"""Synthetic fixtures only; no original game glyph assets."""
import json
from pathlib import Path
import struct
import tempfile

import numpy as np
from PIL import Image
from bake import decode_bitmap, upload_width, parse_members, make_sdf, glyph_distance, bake


def main():
    count = 0
    for byte in range(256):
        a = decode_bitmap(bytes([byte])*64)
        expected = [(byte >> s & 3)*85 for s in (6,4,2,0)]
        assert np.array_equal(a, np.tile(expected, (16,4)))
        count += 256
    # Distinct row and column values prove orientation and stride.
    data = bytes((i*73+19)%256 for i in range(64))
    a = decode_bitmap(data)
    for y in range(16):
        for x in range(16):
            assert a[y,x] == (data[y*4+x//4] >> (6-2*(x%4)) & 3)*85
            count += 1
    for width in range(256):
        assert upload_width(width) == min(16, 4*(width//4+1))
        count += 1
    for scale in (2,4,8):
        for spread in (1,4,8):
            mask=np.zeros((16,16),dtype=np.uint8)
            mask[4:12,4:12]=255
            sdf=make_sdf(mask,scale,spread)
            n=(16+2*(spread+1))*scale
            assert sdf.shape==(n,n) and sdf[n//2,n//2]>127 and sdf[0,0]==0
            assert np.array_equal(sdf,sdf[::-1,:]) and np.array_equal(sdf,sdf[:,::-1])
            assert np.all(make_sdf(np.zeros_like(mask),scale,spread)==0)
            # Coverage levels must influence the reconstructed contour.
            mask[4:12,4]=85
            lo=make_sdf(mask,scale,spread)
            mask[4:12,4]=170
            hi=make_sdf(mask,scale,spread)
            assert (hi>=lo).all() and (hi>lo).any()
            count += 7
    for scale in (2,4,8):
        weak=np.zeros((16,16),dtype=np.uint8);weak[:,7]=85
        strong=weak*3
        d,opacity=glyph_distance(weak,scale,4)
        assert opacity==85 and (d>=128).any()
        assert np.array_equal(d,glyph_distance(strong,scale,4)[0])
        assert glyph_distance(strong,scale,4)[1]==255
        count+=4
    metrics=b''.join(struct.pack('>HB',0x20+i,i%17) for i in range(40))
    bitmaps=bytes([0x1b,0xe4,0x55,0xff])*16*40
    mapping=struct.pack('<HHHH',0x41,0x0041,0x8140,0x3000)
    for m,b,c in [(b'',b'',None),(metrics+b'\0',bitmaps,None),
                    (metrics,bitmaps[:-1],None),(metrics,bitmaps+bytes(64),None),
                    (metrics,bitmaps,b'\0'),(metrics[:3]*40,bitmaps,None)]:
        try: parse_members(m,b,c)
        except ValueError: count+=1
        else: raise AssertionError('accepted malformed data')
    with tempfile.TemporaryDirectory() as d:
        out=Path(d)/'out'
        r=bake(metrics,bitmaps,mapping,out,scale=4,spread=4,page_size=512)
        assert len(r['glyphs'])==40 and len(r['pages'])==3
        assert r['native_fallback_index'] is None
        assert r['input_conversion_pairs']==[(0x41,0x41),(0x8140,0x3000)]
        assert json.loads((out/'manifest.json').read_text())['glyphs']==r['glyphs']
        for g in r['glyphs']:
            im=np.array(Image.open(out/r['pages'][g['page']]))
            x,y,w,h=g['cell_xywh']; i=g['index']; mask=decode_bitmap(bitmaps[i*64:(i+1)*64]);mask[:,upload_width(g['native_width']):]=0
            assert np.array_equal(im[y:y+h,x:x+w],glyph_distance(mask,4,4)[0])
            assert g['opacity_u8']==glyph_distance(mask,4,4)[1]
            count+=1
        try:bake(metrics,bitmaps,mapping,out)
        except FileExistsError:count+=1
        else:raise AssertionError('reused output folder')
    print(count,'synthetic decoder, metric, SDF and page checks PASS')


if __name__=='__main__':main()
