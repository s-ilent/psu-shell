#!/usr/bin/env python3
"""Synthetic tests and optional full atlas audit."""
import argparse, hashlib, json, struct
from pathlib import Path
import numpy as np
from PIL import Image
from fontTools.ttLib import TTFont
from bake_outline import OutlinePen, visible_boundary, distance_field


def rect(x,y,X,Y):
    return np.array([[x,y,X,y],[X,y,X,Y],[X,Y,x,Y],[x,Y,x,y]],dtype=float)


def test():
    count=0
    for scale in (2,4,8):
        for spread in (1,2,4):
            pad=spread+4
            n=(16+2*pad)*scale
            coords=(np.arange(n)+.5)/scale-pad
            Y,X=np.meshgrid(coords,coords,indexing='ij')
            # Compare the whole grid against an analytic rectangle SDF.
            a=rect(3,3,13,13)
            field=distance_field(visible_boundary(a),scale,spread,pad)
            qx=np.abs(X-8)-5;qy=np.abs(Y-8)-5
            d=-(np.hypot(np.maximum(qx,0),np.maximum(qy,0))+np.minimum(np.maximum(qx,qy),0))
            expected=np.rint(np.clip(.5+d/(2*spread),0,1)*255).astype(np.uint8)
            assert np.array_equal(field,expected);count+=n*n
            # Overlap should produce the same field as the union rectangle.
            merged=np.concatenate([rect(3,3,9,13),rect(7,3,13,13)])
            assert np.array_equal(distance_field(visible_boundary(merged),scale,spread,pad),expected);count+=n*n
            # Reverse-winding hole and same-winding nested contour.
            inner=rect(6,6,10,10)
            assert np.array_equal(distance_field(visible_boundary(np.concatenate([a,inner])),scale,spread,pad),expected);count+=n*n
            hole=distance_field(visible_boundary(np.concatenate([a,inner[:,[2,3,0,1]]])),scale,spread,pad)
            assert hole[n//2,n//2]<128 and hole[int((pad+4)*scale),int((pad+4)*scale)]>128;count+=2
            assert not field[0,:].any() and not field[:,0].any();count+=2
    pen=OutlinePen(None,1,1,0,0);pen._moveTo((0,0));pen._curveToOne((0,10),(10,10),(10,0));pen._closePath()
    e=np.asarray(pen.edges);assert len(e)>8 and np.allclose(e[:-1,2:],e[1:,:2]);count+=2
    print(count,'analytic distance, winding, overlap, curve and padding checks PASS')


def audit(font,metrics,folder):
    raw=metrics.read_bytes();rows=list(struct.iter_unpack('>HB',raw));m=json.loads((folder/'manifest.json').read_text());cmap=TTFont(font).getBestCmap()
    assert m['metrics_sha256']==hashlib.sha256(raw).hexdigest() and m['font_sha256']==hashlib.sha256(font.read_bytes()).hexdigest()
    assert len(rows)==len(m['glyphs']);images=[np.asarray(Image.open(folder/p)) for p in m['pages']]
    assert all(i.shape==(m['page_size'],)*2 and i.dtype==np.uint8 for i in images)
    used=set();counts={'sdf':0,'blank':0,'native-fallback':0};s=m['scale'];pad=m['pad_native_px'];cell=(16+2*pad)*s
    for i,((key,width),g) in enumerate(zip(rows,m['glyphs'])):
        assert g['index']==i;kind=g['kind'];counts[kind]+=1
        if kind=='native-fallback':assert key not in cmap or 0xe000<=key<=0xf8ff;continue
        assert key in cmap and not 0xe000<=key<=0xf8ff
        if kind=='blank':continue
        p=g['page'];x,y,w,h=g['cell_xywh'];assert (p,x,y) not in used;used.add((p,x,y))
        assert x%cell==0 and y%cell==0 and w==h==cell and x+w<=m['page_size'] and y+h<=m['page_size']
        assert g['plane_xywh']==[-pad,-pad,16+2*pad,16+2*pad] and g['source_xywh']==[x+pad*s,y+pad*s,16*s,16*s]
        d=images[p][y:y+h,x:x+w];assert (d>=128).any() and not (d[0,:].any() or d[-1,:].any() or d[:,0].any() or d[:,-1].any())
    print(counts,'all native rows, page bounds, cell uniqueness and nonblank contours PASS')

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--font',type=Path);p.add_argument('--metrics',type=Path);p.add_argument('--atlas',type=Path);a=p.parse_args();test()
    if a.font and a.metrics and a.atlas:audit(a.font,a.metrics,a.atlas)
