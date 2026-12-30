#!/usr/bin/env python3
"""Check locally baked pages against extracted original glyphs; report aggregates."""
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import map_coordinates
from bake import parse_members, decode_bitmap, upload_width


def audit(source, output):
    m, b, c = [(source/n).read_bytes() for n in ('sega.bin','segafon.bin','sjis2uni.bin')]
    entries,pairs = parse_members(m,b,c)
    manifest = json.loads((output/'manifest.json').read_text())
    assert manifest['schema']==2 and len(entries)==len(manifest['glyphs'])
    assert manifest['input_conversion_pairs']==[list(p) for p in pairs]
    assert manifest['source_sha256']=={n:hashlib.sha256(x).hexdigest() for n,x in zip(('sega.bin','segafon.bin','sjis2uni.bin'),(m,b,c))}
    images = [np.asarray(Image.open(output/n)) for n in manifest['pages']]
    scale, spread = manifest['scale'], manifest['spread_native_px']
    pad, page_size = manifest['pad_native_px'], manifest['page_size']
    cell = (16+2*pad)*scale
    cols = page_size//cell
    assert len(images)==(len(entries)+cols*cols-1)//(cols*cols)
    assert all(im.shape==(page_size,page_size) and im.dtype==np.uint8 for im in images)
    blank = weak = vanished = clipped = dirty_borders = 0
    error = 0.
    grid = np.arange(16)*scale+pad*scale+(scale-1)/2
    coords = np.meshgrid(grid,grid,indexing='ij')
    for i, (key,width) in enumerate(entries):
        g=manifest['glyphs'][i]
        assert (g['index'],g['native_key'],g['native_width'])==(i,key,width)
        page,slot=divmod(i,cols*cols); x,y=slot%cols*cell,slot//cols*cell
        assert g['page']==page and g['cell_xywh']==[x,y,cell,cell]
        assert g['source_xywh']==[x+pad*scale,y+pad*scale,16*scale,16*scale]
        sdf=images[page][y:y+cell,x:x+cell]
        mask=decode_bitmap(b[i*64:(i+1)*64]);w=upload_width(width)
        clipped+=bool(mask[:,w:].any());mask[:,w:]=0
        peak=int(mask.max());opacity=peak if 0<peak<128 else 255
        assert g['opacity_u8']==opacity
        weak+=opacity<255;blank+=peak==0
        vanished+=peak>0 and not (sdf>=128).any()
        dirty_borders+=bool(sdf[0,:].any() or sdf[-1,:].any() or sdf[:,0].any() or sdf[:,-1].any())
        # Approximate one-native-pixel AA footprint, not a GPU render test.
        d=(map_coordinates(sdf.astype(np.float32)/255,coords,order=1,prefilter=False)-.5)*2*spread
        predicted=np.clip(d+.5,0,1)*opacity/255
        error+=float(np.mean(np.abs(predicted-mask/255)))
    keys = {k for k,_ in entries}
    missing=sum(v not in keys for _,v in pairs)
    assert not vanished and not dirty_borders
    result={'glyphs':len(entries),'conversion_pairs':len(pairs),'blank':blank,'low_coverage':weak,'vanished':vanished,'native_upload_width_excludes_ink':clipped,'nonzero_cell_borders':dirty_borders,'missing_conversion_targets':missing,'approx_native_pixel_coverage_mae':error/len(entries),'pages':len(images),'uncompressed_r8_bytes':sum(im.nbytes for im in images)}
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('source',type=Path);p.add_argument('output',type=Path)
    a=p.parse_args();print(json.dumps(audit(a.source,a.output),indent=2))
