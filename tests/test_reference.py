"""Replay the native control traces through the actual C mapping function.
Usage: python tests/test_reference.py [combined-v0.6-log.txt]
No game binaries or user logs are bundled.
"""
from _repo import ROOT as _REPO_ROOT
from source_view import source
import ctypes as c, re, struct, subprocess, tempfile, sys
from pathlib import Path
from collections import defaultdict
src=source()
f=src[src.index('static int reference_delta('):src.index('/* Menu domain:')]
with tempfile.TemporaryDirectory() as td:
    p=Path(td);(p/'ref.c').write_text('typedef unsigned int u32;\n'+f.replace('static int reference_delta','int reference_delta'))
    subprocess.run(['cc','-include',str(_REPO_ROOT/'core/display_domain.h'),'-shared','-fPIC','-O2',str(p/'ref.c'),'-o',str(p/'ref.so')],check=True)
    lib=c.CDLL(str(p/'ref.so'));fn=lib.reference_delta
    fn.argtypes=[c.c_uint32]*5+[c.c_int,c.POINTER(c.c_float),c.POINTER(c.c_float)];fn.restype=c.c_int
    def delta(site,update,flags,w,h,active=1):
        x,y=c.c_float(),c.c_float();r=fn(site,update,flags,w,h,active,c.byref(x),c.byref(y));return r,x.value,y.value
    keys=[(0x59400e,0,0),(0x59407f,0,0),(0x5c19c5,0,0),(0x56c5e4,0x56c464,0x00100004),(0x56f186,0x56efde,0x00100005),(0x590af5,0x59083b,0x80000004)]
    for k,expected in zip(keys,[(3,192,1332)]*3+[(4,2368,1332)]*2+[(5,192,108)]):
        assert all(abs(a-b)<0.001 for a,b in zip(delta(*k,3840,2160),expected))
        for w,h,active in [(1280,720,1),(1920,1200,1),(3840,2160,0)]:assert delta(*k,w,h,active)[0]==0
    for k in [(0x64a65a,0x64a62a,0x18),(0x64dd20,0x493bfa,0x80000014),(0x5737b0,0x5736b6,0),(0x5d209c,0,0),(0x4b75e5,0,0),(0x58403f,0,0)]:assert delta(*k,3840,2160)[0]==0
    print('30 mapping/guard checks PASS')
    if len(sys.argv)>1:
        runs=[]
        for line in Path(sys.argv[1]).read_text().splitlines():
            if line.startswith('['):
                end=line.find('] ')
                if end>1:line=line[end+2:]
            if line.startswith('PSU UI trace'):runs.append(defaultdict(list));continue
            if 'vertices site=' not in line:continue
            d=dict(re.findall(r'(\w+)=([^\s]+)',line));k=tuple(int(d.get(x,'0'),16) for x in ('site','update_return','flags'))
            if k not in keys:continue
            bounds=tuple(struct.unpack('!f',bytes.fromhex(v[2:]))[0] for v in d['bounds_bits'].split(','));runs[-1][k].append(bounds)
        assert len(runs)==3
        total=0;maxerr=0
        for k in keys:
            a,b=runs[1][k],runs[2][k];assert len(a)==len(b) and a
            _,dx,dy=delta(*k,3840,2160)
            for u,v in zip(a,b):
                err=max(abs((x-d)*3-y*3) for x,y,d in zip(u,v,(dx,dy,dx,dy)));maxerr=max(maxerr,err);assert err<0.01,(k,u,v,err);total+=1
            print('0x%08X'%k[0],len(a),'matched batches')
        print(total,'matched native batches; max coordinate error',maxerr,'pixels PASS')
