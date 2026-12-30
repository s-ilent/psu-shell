"""Analyze a v0.8.4 capture ZIP. Requires numpy and Pillow.
Consecutive frames may move; image metrics are descriptive, not equivalence proof.
"""
import argparse, io, json, struct, zipfile
import numpy as np
from PIL import Image

def decode_dds(data):
    if data[:4]!=b'DDS ' or len(data)<128:raise ValueError('not a DDS')
    h,w=struct.unpack_from('<II',data,12)
    fourcc=struct.unpack_from('<I',data,84)[0]
    offset=128
    if fourcc==int.from_bytes(b'DX10','little'):
        if len(data)<148 or struct.unpack_from('<I',data,128)[0]!=10:raise ValueError('expected RGBA16F DX10 DDS')
        offset=148
    elif fourcc!=113:raise ValueError(f'expected D3DFMT_A16B16G16R16F (113), got {fourcc}')
    if not w or not h or len(data)<offset+w*h*8:raise ValueError('truncated image')
    return np.frombuffer(data,dtype='<f2',count=w*h*4,offset=offset).reshape(h,w,4).astype(np.float32)

def report(path):
    with zipfile.ZipFile(path) as z:
        names=set(z.namelist());r={'files':sorted(names)};diff=None
        if {'original.png','perpixel.png'}<=names:
            a,b=(np.asarray(Image.open(io.BytesIO(z.read(n))).convert('RGB'),dtype=np.int16) for n in ('original.png','perpixel.png'))
            if a.shape==b.shape:
                diff=np.abs(a-b);r['comparison']={'mae_8bit':float(diff.mean()),'pixel_fraction_changed':float(np.any(diff!=0,axis=2).mean()),'p99_absolute_channel_error':float(np.percentile(diff,99)), 'note':'Adjacent frames; animation/camera movement is not isolated.'}
        if 'depthnormals.dds' in names:
            a=decode_dds(z.read('depthnormals.dds')); valid=np.isfinite(a).all(axis=2)&(a[:,:,2]>0)
            if diff is not None and diff.shape[:2]==valid.shape and valid.any():
                region=diff[valid];r['comparison']['depth_covered_mae_8bit']=float(region.mean());r['comparison']['depth_covered_p99_absolute_channel_error']=float(np.percentile(region,99));r['comparison']['depth_covered_fraction_changed']=float(np.any(region!=0,axis=1).mean())
            d=a[:,:,2][valid];r['depthnormals']={'width':a.shape[1],'height':a.shape[0],'valid_pixels':int(valid.sum()),'valid_fraction':float(valid.mean()),'depth_percentiles':dict(zip(('min','median','max'),map(float,np.percentile(d,[0,50,100])))) if d.size else {},'note':'Coverage depends on the capture build; zero depth means uncovered.'}
        return r
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('capture');a=p.parse_args();print(json.dumps(report(a.capture),indent=2))
