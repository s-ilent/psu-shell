#!/usr/bin/env python3
"""Offline outline SDF bake in native PSU row order; no font redistribution."""
import argparse, hashlib, json, math, struct
from pathlib import Path
import numpy as np
from numba import njit
from PIL import Image
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
from calibrate_alignment import audit
from rodin_variants import resolve_variants
from shapely import linestrings, get_parts, polygonize, union_all

class OutlinePen(BasePen):
    def __init__(self, gs, sx, sy, dx, baseline):
        super().__init__(gs)
        self.sx,self.sy,self.dx,self.baseline=sx,sy,dx,baseline
        self.edges=[]; self.first=self.last=None
    def point(self,p):return (p[0]*self.sx+self.dx,self.baseline-p[1]*self.sy)
    def _moveTo(self,p):self.first=self.last=self.point(p)
    def line(self,p):
        if p!=self.last:self.edges.append((*self.last,*p))
        self.last=p
    def _lineTo(self,p):self.line(self.point(p))
    @staticmethod
    def flat(p,a,b):
        dx,dy=b[0]-a[0],b[1]-a[1];ll=dx*dx+dy*dy
        t=max(0.,min(1.,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/ll)) if ll else 0.
        return math.hypot(p[0]-a[0]-t*dx,p[1]-a[1]-t*dy)
    @staticmethod
    def mid(a,b):return ((a[0]+b[0])*.5,(a[1]+b[1])*.5)
    def cubic(self,a,b,c,d,depth=0):
        if max(self.flat(b,a,d),self.flat(c,a,d))<=1/128:self.line(d);return
        if depth>=18:raise ValueError('curve subdivision limit')
        ab,bc,cd=self.mid(a,b),self.mid(b,c),self.mid(c,d)
        abc,bcd=self.mid(ab,bc),self.mid(bc,cd);m=self.mid(abc,bcd)
        self.cubic(a,ab,abc,m,depth+1);self.cubic(m,bcd,cd,d,depth+1)
    def _curveToOne(self,b,c,d):self.cubic(self.last,self.point(b),self.point(c),self.point(d))
    def _qCurveToOne(self,b,c):
        a=self.last;b=self.point(b);c=self.point(c)
        q1=(a[0]+2*(b[0]-a[0])/3,a[1]+2*(b[1]-a[1])/3);q2=(c[0]+2*(b[0]-c[0])/3,c[1]+2*(b[1]-c[1])/3)
        self.cubic(a,q1,q2,c)
    def _closePath(self):self.line(self.first);self.first=self.last=None
    def _endPath(self):self._closePath()

def visible_boundary(edges):
    """Resolve overlapping contours by nonzero fill before measuring distances.

    Polygonize the noded vector segments, retain faces with nonzero original
    winding, and remove internal edges. The input is never a raster mask.
    """
    lines=linestrings(edges.reshape(-1,2,2))
    faces=get_parts(polygonize(get_parts(union_all(lines))))
    a,b,c,d=edges.T
    selected=[]
    for face in faces:
        point=face.representative_point();x,y=point.x,point.y
        up=(b<=y)&(y<d);down=(d<=y)&(y<b);crossing=up|down
        if not crossing.any():continue
        cross=a[crossing]+(y-b[crossing])*(c[crossing]-a[crossing])/(d[crossing]-b[crossing])
        winding=np.sum(np.where(up[crossing],1,-1)[cross>x])
        if winding:selected.append(face)
    if not selected: return np.empty((0,4),dtype=np.float64)
    filled=union_all(selected)
    parts=[]
    for poly in get_parts(filled):
        for ring in (poly.exterior,*poly.interiors):
            xy=np.asarray(ring.coords,dtype=np.float64)
            parts.append(np.concatenate([xy[:-1],xy[1:]],axis=1))
    return np.concatenate(parts) if parts else np.empty((0,4),dtype=np.float64)


@njit(cache=True)
def distance_field(edges,scale,spread,pad):
    """Distances to flattened vector segments; nonzero winding sign."""
    n=(16+2*pad)*scale
    d2=np.full((n,n),float(spread*spread),dtype=np.float64);wind=np.zeros((n,n+1),dtype=np.int32)
    for a,b,c,d in edges:
        vx,vy=c-a,d-b;ll=vx*vx+vy*vy
        if ll<=0:continue
        lo=max(0,int(math.floor((min(a,c)-spread+pad)*scale-.5)));hi=min(n,int(math.ceil((max(a,c)+spread+pad)*scale-.5))+1)
        top=max(0,int(math.floor((min(b,d)-spread+pad)*scale-.5)));bot=min(n,int(math.ceil((max(b,d)+spread+pad)*scale-.5))+1)
        for j in range(top,bot):
            y=(j+.5)/scale-pad
            for i in range(lo,hi):
                x=(i+.5)/scale-pad;t=max(0.,min(1.,((x-a)*vx+(y-b)*vy)/ll));dx=x-a-t*vx;dy=y-b-t*vy;v=dx*dx+dy*dy
                if v<d2[j,i]:d2[j,i]=v
            if (b<=y<d) or (d<=y<b):
                cross=a+(y-b)*vx/vy;end=max(0,min(n,int(math.ceil((cross+pad)*scale-.5))))
                if end>0:
                    sign=1 if d>b else -1;wind[j,0]+=sign;wind[j,end]-=sign
    out=np.empty((n,n),dtype=np.uint8)
    for j in range(n):
        w=0
        for i in range(n):
            w+=wind[j,i];dist=math.sqrt(d2[j,i])*(1 if w else -1)
            out[j,i]=int(round(max(0.,min(1.,.5+dist/(2*spread)))*255))
    return out

def bake(font_path,metrics_path,output,scale=4,spread=2,page_size=2048,bitmaps_path=None):
    if scale not in (2,4,8) or not 1<=spread<=4 or page_size not in (512,1024,2048,4096):raise ValueError('unsupported profile')
    raw=Path(metrics_path).read_bytes()
    if not raw or len(raw)%3:raise ValueError('invalid metrics')
    entries=list(struct.iter_unpack('>HB',raw))
    if any(a[0]>=b[0] for a,b in zip(entries,entries[1:])):raise ValueError('unordered keys')
    font=TTFont(font_path);cmap=font.getBestCmap();gs=font.getGlyphSet();sy=16/font['head'].unitsPerEm;baseline=13.5;pad=spread+4
    alignment=None;bits=None;variants={}
    if bitmaps_path is not None:
        alignment,_=audit(font_path,metrics_path,bitmaps_path);bits=Path(bitmaps_path).read_bytes();baseline=alignment['baseline'];variants=resolve_variants(font)
    cell=(16+2*pad)*scale;cols=page_size//cell
    if not cols:raise ValueError('cell does not fit')
    output=Path(output);output.mkdir(parents=True,exist_ok=False)
    page=np.zeros((page_size,page_size),dtype=np.uint8);pages=[];glyphs=[];slot=0
    def flush():
        name=f'page-{len(pages):04d}.png';Image.fromarray(page).save(output/name);pages.append(name);page.fill(0)
    for index,(key,width) in enumerate(entries):
        g={'index':index,'kind':'native-fallback'}
        if key not in cmap or 0xe000<=key<=0xf8ff:glyphs.append(g);continue
        name=cmap[key];adv=font['hmtx'][name][0];sx=min(sy,width/adv) if adv>0 else sy;dx=(width-adv*sx)*.5 if adv>0 else 0.
        if alignment:
            name=variants.get(key,name)
            sx=gy=alignment['scale']/font['head'].unitsPerEm;dx=alignment['origin'];by=baseline
        else:gy,by=sy,baseline
        pen=OutlinePen(gs,sx,gy,dx,by);gs[name].draw(pen)
        if not pen.edges:g['kind']='blank';glyphs.append(g);continue
        edges=visible_boundary(np.asarray(pen.edges,dtype=np.float64))
        if not len(edges):glyphs.append(g);continue
        xx=edges[:,[0,2]];yy=edges[:,[1,3]]
        bounds=[float(xx.min()),float(yy.min()),float(xx.max()),float(yy.max())]
        if min(bounds[:2]) < -pad+spread or max(bounds[2:]) >16+pad-spread:raise ValueError(f'outline exceeds cell: {index}: {bounds}')
        field=distance_field(edges,scale,spread,pad)
        if not (field>=128).any():glyphs.append(g);continue
        if field[0,:].any() or field[-1,:].any() or field[:,0].any() or field[:,-1].any():raise ValueError(f'nonzero border: {index}')
        x=(slot%cols)*cell;y=(slot//cols)*cell;page[y:y+cell,x:x+cell]=field
        g.update(kind='sdf',page=len(pages),cell_xywh=[x,y,cell,cell],plane_xywh=[-pad,-pad,16+2*pad,16+2*pad],source_xywh=[x+pad*scale,y+pad*scale,16*scale,16*scale])
        glyphs.append(g);slot+=1
        if slot==cols*cols:flush();slot=0
    if slot:flush()
    manifest={'schema':3,'profile':'aoti-vector-outline','font_sha256':hashlib.sha256(Path(font_path).read_bytes()).hexdigest(),'metrics_sha256':hashlib.sha256(raw).hexdigest(),'scale':scale,'spread_native_px':spread,'baseline_native_px':baseline,'em_native_px':16,'flatten_tolerance_native_px':1/128,'fill_rule':'nonzero; internal edges removed','pad_native_px':pad,'page_size':page_size,'pages':pages,'encoding':'linear R8; 0.5 edge; positive inside','glyphs':glyphs}
    if alignment:manifest['alignment']={'method':'native-ink-box-50pct-v2-variants','scale_native_px':alignment['scale'],'origin_native_px':alignment['origin'],'baseline_native_px':alignment['baseline'],'exceptions':alignment['exceptions'],'glyph_variants':alignment['glyph_variants'],'bitmaps_sha256':hashlib.sha256(bits).hexdigest()}
    (output/'manifest.json').write_text(json.dumps(manifest,separators=(',',':'))+'\n');return manifest

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--font',required=True,type=Path);p.add_argument('--metrics',required=True,type=Path);p.add_argument('--bitmaps',type=Path);p.add_argument('--out',required=True,type=Path);p.add_argument('--scale',type=int,default=4);p.add_argument('--spread',type=int,default=2);p.add_argument('--page-size',type=int,default=2048);a=p.parse_args()
    from collections import Counter
    m=bake(a.font,a.metrics,a.out,a.scale,a.spread,a.page_size,a.bitmaps);print(Counter(g['kind'] for g in m['glyphs']),len(m['pages']),'pages',flush=True)
