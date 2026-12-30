#!/usr/bin/env python3
"""Reproducible candidate scan; outline coverage, not just bounding boxes.
Requires CairoSVG in addition to the outline baker dependencies.
"""
import argparse
from functools import lru_cache
from io import BytesIO
import json, struct
from pathlib import Path
import numpy as np
from PIL import Image
import cairosvg
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.boundsPen import BoundsPen
from calibrate_alignment import audit, decode, ink_box, predict, placement
from rodin_variants import resolve_variants, feature_targets

def compare(font_path, metrics_path, bitmaps_path):
    report,_=audit(font_path,metrics_path,bitmaps_path)
    f=TTFont(font_path);gs=f.getGlyphSet();cmap=f.getBestCmap();upem=f['head'].unitsPerEm
    variants=resolve_variants(f)
    rows=list(struct.iter_unpack('>HB',Path(metrics_path).read_bytes()))
    bits=Path(bitmaps_path).read_bytes()
    scale=report['scale']/upem;origin=report['origin'];baseline=report['baseline']
    @lru_cache(None)
    def path(name):
        p=SVGPathPen(gs);gs[name].draw(p);return p.getCommands()
    @lru_cache(None)
    def box(name):
        p=BoundsPen(gs);gs[name].draw(p);return p.bounds
    def raster(name,sx=scale,sy=scale,dx=origin,dy=baseline):
        svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="384" height="384" viewBox="-4 -4 24 24"><path d="{path(name)}" transform="translate({dx} {dy}) scale({sx} {-sy})" fill="white"/></svg>'
        im=Image.open(BytesIO(cairosvg.svg2png(bytestring=svg.encode()))).getchannel('A')
        return np.asarray(im,dtype=float).reshape(24,16,24,16).mean((1,3))/255
    def scores(a,n):
        A=a>=.5;N=n>=.5
        return {'normalized_alpha_l1':float(np.abs(a-n).sum()/max(n.sum(),1)), 'iou50':float((A&N).sum()/max((A|N).sum(),1))}
    tags=('hwid','fwid','pwid','twid','qwid','jp78','jp83','jp90','jp04')
    count=0;shortlist=[];selected=[];min_margin=100.;visible=0
    for i,(k,w) in enumerate(rows):
        if k not in cmap or 0xe000<=k<=0xf8ff:continue
        name=cmap[k];b=box(name);chosen=variants.get(k,name)
        if b is None:continue
        x0,y0,x1,y1=predict(np.asarray(box(chosen)),scale,origin,baseline)
        min_margin=min(min_margin,x0+6,y0+6,22-x1,22-y1);visible+=1
        n=np.pad(decode(bits[i*64:(i+1)*64],w)/3.,4)
        ref=ink_box(n[4:20,4:20]*3)
        if ref is None:continue
        base=np.abs(predict(np.asarray(b),scale,origin,baseline)-ref).mean()
        # Candidate scan only, no automatic selection.
        candidates={}
        for tag in tags:
            for g in feature_targets(f,tag,name)-{name}:candidates[g]=tag
        for g,tag in candidates.items():
            if box(g) is None:continue
            err=np.abs(predict(np.asarray(box(g)),scale,origin,baseline)-ref).mean();count+=1
            if base-err>=.5:
                shortlist.append({'key':f'U+{k:04X}','feature':tag,'glyph':g,'edge_gain':float(base-err),'default':scores(raster(name),n),'candidate':scores(raster(g),n)})
        if k in variants:
            legacy=placement(k,w,f['hmtx'][name][0],upem,b,ref,report['scale'],origin,baseline)
            selected.append({'key':f'U+{k:04X}','default':scores(raster(name),n),'prior_adjusted':scores(raster(name,*legacy),n),'selected':scores(raster(chosen),n)})
    assert visible==8167 and min_margin>=2
    return {'candidate_pairs':count,'shortlist':shortlist,'selected':selected,'visible':visible,'minimum_margin':min_margin}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('font','metrics','bitmaps'):p.add_argument(k,type=Path)
    a=p.parse_args();print(json.dumps(compare(a.font,a.metrics,a.bitmaps),indent=2))
