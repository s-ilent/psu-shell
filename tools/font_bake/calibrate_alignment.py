#!/usr/bin/env python3
"""Compare PSU's native ink boxes with Rodin outlines; original assets stay local."""
import argparse, hashlib, json, struct
from pathlib import Path
import numpy as np
from fontTools.ttLib import TTFont
from fontTools.pens.boundsPen import BoundsPen
from rodin_variants import resolve_variants

FONT_SHA='e76f8e1aa3881c7a608068ece001837cb6e787093e5306cb60e157c14e5aa95f'
METRICS_SHA='bec378030b9621b06e7d0059e41c094d6b97fb67fe0f33087d0d65ba70f9a0e4'
BITMAP_SHA='3ab413fdf89c974b21b665738d382d6332103e704d0a8d65cfd90d5dd239f729'

def sha(data): return hashlib.sha256(data).hexdigest()

def decode(packed,width):
    a=((np.frombuffer(packed,dtype=np.uint8).reshape(16,4,1)>>np.array([6,4,2,0]))&3).reshape(16,16)
    a[:,min(16,((width+4)//4)*4):]=0
    return a

def ink_box(a,threshold=2):
    y,x=np.where(a>=threshold)
    return None if not len(x) else np.array([x.min(),y.min(),x.max()+1,y.max()+1],float)

def predict(box,scale,origin,baseline):
    return np.array([box[0]*scale+origin,baseline-box[3]*scale,box[2]*scale+origin,baseline-box[1]*scale])

def robust_fit(boxes,native):
    # Isotropic scale; one common origin and baseline. Soft-L1 IRLS, deterministic.
    x0,y0,x1,y1=boxes.T; z=np.zeros_like(x0); o=np.ones_like(x0)
    A=np.stack([np.stack([x0,o,z],1),np.stack([-y1,z,o],1),np.stack([x1,o,z],1),np.stack([-y0,z,o],1)],1).reshape(-1,3)
    Y=native.ravel();p=np.array([16.,0.,13.5])
    for _ in range(100):
        weight=(1+((A@p-Y)/.75)**2)**(-.25)
        q=np.linalg.lstsq(A*weight[:,None],Y*weight,rcond=None)[0]
        if np.max(np.abs(q-p))<1e-10: p=q;break
        p=q
    return p

def placement(key,width,advance,upem,box,native,scale,origin,baseline):
    # Explicit exceptional narrow forms. Fraction slash and other intentional
    # overhangs are NOT clipped to advance. The native ink box is the reference.
    sx=sy=scale/upem;dx=origin;dy=baseline
    if key in (0x25,0x7e) and native is not None and box is not None:
        if (box[2]-box[0])*sx > native[2]-native[0]+1.5:
            sx=(native[2]-native[0])/(box[2]-box[0]);dx=native[0]-box[0]*sx
        if key==0x7e:dy=(native[1]+native[3]+(box[1]+box[3])*sy)*.5
    return sx,sy,dx,dy

def audit(font_path,metrics_path,bitmaps_path):
    raw=Path(metrics_path).read_bytes();bits=Path(bitmaps_path).read_bytes();font_raw=Path(font_path).read_bytes()
    if (sha(font_raw),sha(raw),sha(bits))!=(FONT_SHA,METRICS_SHA,BITMAP_SHA):raise ValueError('alignment profile requires pinned Rodin and AOTI native members')
    rows=list(struct.iter_unpack('>HB',raw));font=TTFont(font_path);cmap=font.getBestCmap();gs=font.getGlyphSet();upem=font['head'].unitsPerEm
    variants=resolve_variants(font)
    data=[];counts={'rows':len(rows),'unmapped':0,'blank':0,'no_reference_contour':0,'compared':0}
    for i,(key,width) in enumerate(rows):
        if key not in cmap or 0xe000<=key<=0xf8ff:counts['unmapped']+=1;continue
        name=cmap[key];pen=BoundsPen(gs);gs[name].draw(pen)
        if pen.bounds is None:counts['blank']+=1;continue
        a=decode(bits[i*64:(i+1)*64],width);n=ink_box(a)
        if n is None:counts['no_reference_contour']+=1;continue
        data.append((i,key,width,font['hmtx'][name][0],np.array(pen.bounds,float),n,ink_box(a,1)))
    counts['compared']=len(data)
    ids,k,w,adv,b,n,outer=map(np.array,zip(*data));B=b/upem
    held=ids%5==0;train=(w==16)&~held
    scale,origin,baseline=robust_fit(B[train],n[train]);scale,origin,baseline=map(float,(scale,origin,baseline))
    old=[];new=[];common=[]
    for key,width,advance,box,ref in zip(k,w,adv,b,n):
        sx=min(16/upem,width/advance) if advance>0 else 16/upem;dx=(width-advance*sx)*.5 if advance>0 else 0.
        old.append([box[0]*sx+dx,13.5-box[3]*16/upem,box[2]*sx+dx,13.5-box[1]*16/upem])
        common.append(predict(box/upem,scale,origin,baseline))
        if key in variants:
            pen=BoundsPen(gs);gs[variants[key]].draw(pen);box=np.asarray(pen.bounds)
        new.append(predict(box/upem,scale,origin,baseline))
    old,new,common=map(np.array,(old,new,common))
    def scores(sel):
        return {'count':int(sel.sum()),'old_mae':float(np.abs(old[sel]-n[sel]).mean()),'common_mae':float(np.abs(common[sel]-n[sel]).mean()),'calibrated_mae':float(np.abs(new[sel]-n[sel]).mean()),'old_p95':float(np.quantile(np.abs(old[sel]-n[sel]),.95)),'new_p95':float(np.quantile(np.abs(new[sel]-n[sel]),.95))}
    groups={name:scores(sel) for name,sel in [('all',np.ones(len(k),bool)),('held_out',held),('ascii',k<128),('kana',(k>=0x3040)&(k<=0x30ff)),('cjk',(k>=0x4e00)&(k<=0x9fff)),('narrow',w<16)]}
    padding=(new[:,:2].min()>=-4 and new[:,2:].max()<=20)
    report={'counts':counts,'training':int(train.sum()),'scale':scale,'origin':origin,'baseline':baseline,'exceptions':[], 'glyph_variants':{f'U+{k:04X}':v for k,v in variants.items()},'groups':groups,'old_compressed':int((adv*16/upem>w+1e-8).sum()),'over_two_px':int((np.abs(new-n)>2).any(1).sum()),'all_measured_bounds_fit':bool(padding),'threshold_85_sensitivity':{'old_mae':float(np.abs(old-outer).mean()),'new_mae':float(np.abs(new-outer).mean())}}
    return report, (ids,k,w,b,n,old,new)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ('font','metrics','bitmaps'):p.add_argument(key,type=Path)
    args=p.parse_args();report,_=audit(args.font,args.metrics,args.bitmaps);print(json.dumps(report,indent=2,sort_keys=True))
