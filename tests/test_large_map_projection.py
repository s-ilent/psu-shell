"""Exercise large-map projection scaling and optional offline native evidence."""
from _repo import ROOT as _REPO_ROOT
import argparse, ctypes as c, math, re, struct, subprocess, tempfile
from pathlib import Path
from source_view import source

parser = argparse.ArgumentParser()
parser.add_argument('--exe', type=Path)
args = parser.parse_args()
s = source()
part = s[s.index('static int radar_delta'):s.index('static u32 radar_camera_mode')]
A = c.c_float * 4
P = c.POINTER(c.c_float)
U = c.c_uint32
preset = (-.425, -.45555556, .5, .6666667)
small_preset = (.75, -.6722222, .5, .6666667)
if args.exe:
    b = args.exe.read_bytes(); pe = struct.unpack_from('<I', b, 0x3c)[0]
    assert b[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I', b, pe+24+28)[0]; assert base == 0x400000
    nsec = struct.unpack_from('<H', b, pe+6)[0]; opt = struct.unpack_from('<H', b, pe+20)[0]
    sections = [struct.unpack_from('<IIII', b, pe+24+opt+40*i+8) for i in range(nsec)]
    def at(va, n):
        for _, rva, size, raw in sections:
            d = va-base-rva
            if 0 <= d and d+n <= size: return b[raw+d:raw+d+n]
        raise AssertionError(hex(va))
    spans = {
        0x5d4b00: '8b 08 83 ec 0c 85 c9 74 69 a1 90 fe 93 00 d9 04 c5 44 f8 88 00 8b 14 c5 e4 f7 88 00 d9 04 c5 48',
        0x5d4b20: 'f8 88 00 8b 04 c5 e8 f7 88 00 89 44 24 08 d9 1c 24 8b 41 04 85 c0 89 54 24 04 74 34 8b ca d9 98',
        0x5d4b40: '28 01 00 00 8b 54 24 08 89 88 20 01 00 00 8b 0c 24 89 88 2c 01 00 00 8b 88 30 01 00 00 83 c9 02',
        0x5d4b60: '89 90 24 01 00 00 89 88 30 01 00 00 83 c4 0c c3 dd d8 83 c4 0c c3',
        0x88f8c4: '00 00 40 3f c1 16 2c bf',
        0x5d50b1: 'e8 ca f9 ff ff',
        0x5d45c7: 'e8 b4 05 00 00',
        0x5d45bf: '8b 46 28 85 c0 74 06 50 e8 b4 05 00 00 8b c6 5e e9 7c 0e 00 00',
        0x5d50a0: '8a 44 24 28 38 45 40 74 16 84 c0 88 45 40 74 08 55 e8 ca f9 ff ff eb 07 8b c5 e8 41 fa ff ff',
        0x5d4b80: 'a1 b0 e9 d5 00 83 ec 14 85 c0 55 8b 6c 24 1c 0f 84 14 06 00 00',
        0x5d4a80: '83 ec 0c a1 90 fe 93 00 d9 04 c5 44 f8 88 00 8b 0c c5 14 f8 88 00 d9 04 c5 48 f8 88 00 8b 14 c5',
        0x5d4aa0: '18 f8 88 00 8b 44 24 10 d9 1c 24 8b 00 8b 40 04 85 c0 89 4c 24 04 89 54 24 08 74 30 89 88 20 01',
        0x5d4ac0: '00 00 d9 98 28 01 00 00 8b 0c 24 89 88 2c 01 00 00 8b 88 30 01 00 00 83 c9 02 89 90 24 01 00 00',
        0x5d4ae0: '89 88 30 01 00 00 83 c4 0c c2 04 00 dd d8 83 c4 0c c2 04 00',
        0x88f8f4: '9a 99 d9 be 94 3e e9 be',
        0x88f924: '00 00 00 3f ab aa 2a 3f',
        0x489793: 'd9 46 04 83 c4 0c d9 e0 6a 00 51 8b 0e d9 1c 24 51 8d 54 24 5c 52 e8 22 23 29 00 8b 46 0c 8b 4e',
        0x4897b3: '08 68 00 00 80 3f 50 51 8d 54 24 2c 52 e8 eb 22 29 00 8d 44 24 30 50 8d 4c 24 74 51 8d 94 24 b8',
        0x4897d3: '00 00 00 52 e8 74 24 29 00 53 8d 84 24 c0 00 00 00 50 53 e8 65 24 29 00 83 c4 38 5b 8b e5 5d c3',
    }
    for va, hx in spans.items():
        expected = bytes.fromhex(hx); assert at(va, len(expected)) == expected, hex(va)
    preset = struct.unpack('<4f', at(0x88f8f4, 8)+at(0x88f924, 8))
    small_preset = struct.unpack('<4f', at(0x88f8c4, 8)+at(0x88f924, 8))
    print(len(spans), 'native setter, projection and table signatures PASS')

with tempfile.TemporaryDirectory() as d:
    d=Path(d)
    (d/'t.c').write_text('typedef unsigned int u32;\n#include "ui_scale.h"\n'+part+'\nint apply(u32 w,u32 h,u32 mode,int safe,float *p){return radar_scale_large_projection(w,h,mode,safe,p);}\nint sync(u32 w,u32 h,u32 mode,int safe,u32 flags,u32 large,float *p,u32 *dirty){return radar_sync_large_projection(w,h,mode,safe,flags,large,p,dirty); }\nint dispatch(u32 w,u32 h,u32 mode,int safe,u32 flags,u32 large,float *p,u32 *dirty){return radar_sync_projection(w,h,mode,safe,flags,large,p,dirty);}\nint mask(u32 w,u32 h,const float *p,float *q){return radar_map_rect(w,h,1,p,q);}\nvoid set_scale(u32 p){ui_scale_percent=p;}\n')
    subprocess.run(['cc','-shared','-fPIC','-O2','-I',str(_REPO_ROOT/'core'),str(d/'t.c'),'-o',str(d/'t.so')],check=True)
    f=c.CDLL(str(d/'t.so')); f.apply.argtypes=[U,U,U,c.c_int,P]; f.set_scale.argtypes=[U]
    n=0
    def ck(v):
        global n
        assert v; n+=1
    def near(a,b): return abs(a-b)<.004
    for w,h in [(1281,721),(1366,768),(1601,901),(1600,900),(1920,1080),(2560,1440),(3841,2161),(3840,2160),(7680,4320)]:
        for pct in range(50,101):
            f.set_scale(pct); k=pct/100
            for mode in range(23,29):
                p=A(*preset); orig=tuple(p); ck(f.apply(w,h,mode,1,p)==(pct!=100))
                for x,y in [(-1,-1),(-.4,.5),(0,0),(1,1)]:
                    # Evaluate the same native scale-then-translate map in pixel space.
                    # Translation Y is stored down-positive; matrix builder negates it.
                    for j,(extent,v) in enumerate(((w,x),(h,y))):
                        old=(v*orig[j+2]+orig[j]+1)*extent/2
                        new=(v*p[j+2]+p[j]+1)*extent/2
                        ck(near(new,extent*.075+(old-extent*.075)*k))
                before=bytes(p); ck(not f.apply(w,h,mode,1,p)); ck(bytes(p)==before)
                p=A(*preset); before=bytes(p); ck(not f.apply(w,h,mode,0,p)); ck(bytes(p)==before)
    f.set_scale(75)
    for w,h,mode,safe in [(1280,720,28,1),(1280,1024,28,1),(0,0,28,1),(32768,18432,28,1),(3840,2160,22,1),(3840,2160,29,1)]:
        p=A(*preset); before=bytes(p); ck(not f.apply(w,h,mode,safe,p)); ck(bytes(p)==before)
    for i in range(4):
        for v in [0.,math.nan,math.inf,-math.inf,10.]:
            p=A(*preset); p[i]=v; before=bytes(p); ck(not f.apply(3840,2160,28,1,p)); ck(bytes(p)==before)
    for pct in (0,49,101,0xffffffff):
        f.set_scale(pct); p=A(*preset); before=bytes(p); ck(not f.apply(3840,2160,28,1,p)); ck(bytes(p)==before)
    ck(not f.apply(3840,2160,28,1,None))
    f.sync.argtypes=[U,U,U,c.c_int,U,U,P,c.POINTER(U)]; f.sync.restype=c.c_int
    # Native update occurs before marker projection. Late layout readiness,
    # repeated frames, and a fresh camera preset after reopening are distinct.
    for w,h in [(1281,721),(1366,768),(1601,901),(1600,900),(1920,1080),(2560,1440),(3841,2161),(3840,2160),(7680,4320)]:
        for pct in range(50,101):
            f.set_scale(pct)
            for mode in range(23,29):
                p=A(*preset); original=bytes(p); dirty=U(0x81)
                for safe,flags,large in [(0,5,1),(1,1,0),(1,1,1),(1,5,0),(1,4,1),(1,5,2)]:
                    ck(not f.sync(w,h,mode,safe,flags,large,p,c.byref(dirty))); ck(bytes(p)==original and dirty.value==0x81)
                ck(f.sync(w,h,mode,1,5,1,p,c.byref(dirty))==(pct!=100)); ck(dirty.value==(0x83 if pct!=100 else 0x81))
                scaled=bytes(p); dirty.value=0x80
                for _ in range(4):
                    ck(not f.sync(w,h,mode,1,5,1,p,c.byref(dirty))); ck(bytes(p)==scaled and dirty.value==0x80)
                p=A(*preset); ck(f.sync(w,h,mode,1,5,1,p,c.byref(dirty))==(pct!=100)); ck(bytes(p)==scaled)
                ck(not f.sync(w,h,mode,1,5,1,p,None))
    print(n,'large-map projection, pixel mapping, delayed synchronization and guards PASS')
    n=0
    f.dispatch.argtypes=f.sync.argtypes; f.dispatch.restype=c.c_int
    f.mask.argtypes=[U,U,P,P];f.mask.restype=c.c_int
    for w,h in [(1281,721),(1366,768),(1601,901),(1600,900),(1920,1080),(2560,1440),(3841,2161),(3840,2160),(7680,4320)]:
        for pct in range(50,101):
            f.set_scale(pct); k=pct/100
            for mode in range(23,29):
                p=A(*small_preset);orig=tuple(p);dirty=U(0x81)
                # Compare the actual native 124x124 mask with the camera center.
                mask=A();ck(f.mask(w,h,A(1058+(w-1280)*.925,56+(h-720)*.075,124,124),mask))
                ck(f.dispatch(w,h,mode,1,1,0,p,c.byref(dirty))==(pct!=100))
                ck(dirty.value==(0x83 if pct!=100 else 0x81))
                ck(near((p[0]+1)*w/2,mask[0]+mask[2]/2));ck(near((p[1]+1)*h/2,mask[1]+mask[3]/2))
                for x,y in [(-1,-1),(-.4,.5),(0,0),(1,1)]:
                    for j,(extent,v,anchor) in enumerate(((w,x,.925),(h,y,.075))):
                        old=(v*orig[j+2]+orig[j]+1)*extent/2
                        new=(v*p[j+2]+p[j]+1)*extent/2
                        ck(near(new,extent*anchor+(old-extent*anchor)*k))
                scaled=bytes(p);dirty.value=0x80
                ck(not f.dispatch(w,h,mode,1,1,0,p,c.byref(dirty)));ck(bytes(p)==scaled and dirty.value==0x80)
                # A fresh native preset after returning from the full map.
                p=A(*small_preset);ck(f.dispatch(w,h,mode,1,1,0,p,c.byref(dirty))==(pct!=100));ck(bytes(p)==scaled)
                # Both actual dispatcher branches, plus crossed native presets.
                for native,flag,large,expected in [(preset,5,1,pct!=100),(preset,1,0,False),(small_preset,5,1,False),(small_preset,1,1,False),(small_preset,5,0,False),(small_preset,0,0,False),(small_preset,4,0,False),(small_preset,1,2,False)]:
                    a=A(*native);before=bytes(a);dirty.value=0x80
                    ck(f.dispatch(w,h,mode,1,flag,large,a,c.byref(dirty))==expected)
                    ck((bytes(a)!=before)==expected and dirty.value==(0x82 if expected else 0x80))
                p=A(*small_preset);before=bytes(p);dirty.value=0x80
                ck(not f.dispatch(w,h,mode,0,1,0,p,c.byref(dirty)));ck(bytes(p)==before and dirty.value==0x80)
    f.set_scale(75)
    for w,h,mode in [(1280,720,28),(1280,1024,28),(0,0,28),(32768,18432,28),(3840,2160,22),(3840,2160,29)]:
        p=A(*small_preset);before=bytes(p);dirty=U(0x80)
        ck(not f.dispatch(w,h,mode,1,1,0,p,c.byref(dirty)));ck(bytes(p)==before and dirty.value==0x80)
    for i in range(4):
        for v in (0.,math.nan,math.inf,-math.inf,10.):
            p=A(*small_preset);p[i]=v;before=bytes(p);dirty=U(0x80)
            ck(not f.dispatch(3840,2160,28,1,1,0,p,c.byref(dirty)));ck(bytes(p)==before and dirty.value==0x80)
    for pct in (0,49,101,0xffffffff):
        f.set_scale(pct);p=A(*small_preset);before=bytes(p);dirty=U(0x80)
        ck(not f.dispatch(3840,2160,28,1,1,0,p,c.byref(dirty)));ck(bytes(p)==before and dirty.value==0x80)
    f.set_scale(75);ck(not f.dispatch(3840,2160,28,1,1,0,None,c.byref(dirty)));ck(not f.dispatch(3840,2160,28,1,1,0,A(*small_preset),None))
    print(n,'small-map mask/projection parity, mode switches and guards PASS')
    n=0
    for native,flag,large in [(preset,5,1),(small_preset,1,0)]:
        for old in range(50,101):
            for new in range(50,101):
                p=A(*native); dirty=U(0x80); f.set_scale(old)
                f.dispatch(3840,2160,28,1,flag,large,p,c.byref(dirty))
                f.set_scale(new);dirty.value=0x80
                ck(f.dispatch(3840,2160,28,1,flag,large,p,c.byref(dirty))==(old!=new))
                fresh=A(*native);tmp=U(0);f.dispatch(3840,2160,28,1,flag,large,fresh,c.byref(tmp))
                ck(bytes(p)==bytes(fresh));ck(dirty.value==(0x82 if old!=new else 0x80))
                ck(not f.dispatch(3840,2160,28,1,flag,large,p,c.byref(dirty)))
                f.set_scale(100);f.dispatch(3840,2160,28,1,flag,large,p,c.byref(dirty));ck(bytes(p)==bytes(A(*native)))
    print(n,'cached scale transitions and exact 100% restoration PASS')
