"""Host-only tests of shared menu mapping, icon records and captured menu bounds.
Usage: python tests/test_menu.py [combined v0.8/v0.9 log]
The capture is not bundled. No claim of live rendering or native menu parity.
"""
from _repo import ROOT as _REPO_ROOT
from source_view import source
from pathlib import Path
import ctypes as c, subprocess, tempfile, re, struct, sys, collections, math
s=source()
menu=s[s.index('static int menu_delta'):s.index('static u32 menu_scope_depth')]
font=s[s.index('static int hud_font_delta'):s.index('static unsigned font_samples')]
for name in ['menu_delta','menu_family','menu_producer','map_menu_icon','coherent_font_delta']:
    menu=menu.replace('static int '+name,'int '+name);font=font.replace('static int '+name,'int '+name)
with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/'test.c').write_text('typedef unsigned int u32;\n#define COUNT(x) (sizeof(x)/sizeof((x)[0]))\n'+menu+font)
    subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-shared','-fPIC','-O2',str(p/'test.c'),'-o',str(p/'test.so')],check=True)
    lib=c.CDLL(str(p/'test.so')); U=c.c_uint32; F=c.c_float; P=c.POINTER(F)
    lib.menu_family.argtypes=[U]*3;lib.menu_family.restype=c.c_int
    lib.menu_delta.argtypes=[U,U,c.c_int,P,P];lib.menu_delta.restype=c.c_int
    lib.coherent_font_delta.argtypes=[U,U,c.c_int,U,U,c.c_int]+[F]*4+[P,P];lib.coherent_font_delta.restype=c.c_int
    lib.map_menu_icon.argtypes=[c.POINTER(U),U,U,c.c_int];lib.map_menu_icon.restype=c.c_int
    n=0
    def delta(w,h,active=1):
        dx,dy=F(),F();r=lib.menu_delta(w,h,active,c.byref(dx),c.byref(dy));return r,dx.value,dy.value
    def font_delta(origin,outer,scoped,b,w=3840,h=2160,active=1):
        dx,dy=F(),F();r=lib.coherent_font_delta(origin,outer,scoped,w,h,active,*b,c.byref(dx),c.byref(dy));return r,dx.value,dy.value
    def almost(a,b):return all(abs(x-y)<0.002 for x,y in zip(a,b))
    for w,h,expected in [(1920,1080,(8,48,27)),(2560,1440,(8,96,54)),(3840,2160,(8,192,108))]:
        assert almost(delta(w,h),expected);n+=1
    for w,h,active in [(1280,720,1),(1279,1200,1),(3840,2160,0),(0,0,1),(32768,18432,1)]:assert delta(w,h,active)[0]==0;n+=1
    for u in (0x5bbc4f,0x5b3d7c):assert lib.menu_family(0x5aeba5,u,0);n+=1
    for t in ((0x5aeba5,0x5bbc4f,0x18),(0x5aeba5,0,0),(0x64a65a,0x5bbc4f,0)):assert not lib.menu_family(*t);n+=1
    # All verified producers use the same menu map as backgrounds.
    for arr,wrapper in [('menu_outer',True),('menu_direct',False)]:
        for addr in re.findall(r'0x[0-9a-f]+',re.search(arr+r'\[\]=\{(.*?)\}',s,re.S)[1]):
            a=int(addr,16); o,t=(0x5672ef,a) if wrapper else (a,0)
            assert almost(font_delta(o,t,0,(288,206,301,223)),(8,192,108));n+=1
            assert font_delta(o,t,0,(288,206,301,223),1280,720)[0]==0;n+=1
    assert almost(font_delta(0,0,1,(288,206,301,223)),(8,192,108));n+=1
    assert font_delta(0x5672ef,0x57bda5,0,(1790,1072,1803,1089))[0]==0;n+=1
    assert almost(font_delta(0x5672ef,0x593789,0,(51,1938,61,1952)),(9,192,1332));n+=1
    assert almost(font_delta(0x5672ef,0x56f0e2,0,(3374,1940,3384,1953)),(7,2368,1332));n+=1
    assert almost(font_delta(0x5672ef,0x5910df,0,(824,169,836,186)),(8,192,108));n+=1
    # Icon record transforms preserve ID, colour, depth and flags. Clip and
    # sprite position use the same affine map (equivalent to clip then map).
    def bits(v):return struct.unpack('<I',struct.pack('<f',v))[0]
    def fl(v):return struct.unpack('<f',struct.pack('<I',v))[0]
    for w,h in [(1920,1080),(2560,1440),(3840,2160)]:
        _,dx,dy=delta(w,h);scale=h/720
        vals=[1100,0xabcdef12,*map(bits,[287,211,1,1,283,199,227,282]),bits(-1),1]
        a=(U*12)(*vals);assert lib.map_menu_icon(a,w,h,1)==1
        expected=[(287-dx)*scale,(211-dy)*scale,scale,scale,(283-dx)*scale,(199-dy)*scale,227*scale,282*scale]
        assert almost([fl(a[i]) for i in range(2,10)],expected)
        assert [a[i] for i in [0,1,10,11]]==[vals[i] for i in [0,1,10,11]];n+=1
        # Clip in logical space or transformed space yields same intersection.
        for x0,x1,lo,hi,d in [(278,305,283,510,dx),(190,229,199,481,dy)]:
            assert almost([(max(x0,lo)-d)*scale,(min(x1,hi)-d)*scale], [max((x0-d)*scale,(lo-d)*scale),min((x1-d)*scale,(hi-d)*scale)]);n+=1
    for id,w,h,active,bad in [(999,3840,2160,1,False),(2000,3840,2160,1,False),(1100,1280,720,1,False),(1100,3840,2160,0,False),(1100,3840,2160,1,True)]:
        vals=[id,0,*map(bits,[287,211,1,1,283,199,227,282]),bits(-1),1];
        if bad:vals[2]=0x7fc00000
        a=(U*12)(*vals);assert lib.map_menu_icon(a,w,h,active)==0 and list(a)==vals;n+=1
    print(n,'shared menu / icon / guard checks PASS')
    if len(sys.argv)>1:
        data=Path(sys.argv[1]).read_text().split('PSU UI trace v0.9:')[-1]
        counts=collections.Counter();panels=[]
        for l in data.splitlines():
            if not l.startswith(('font glyph','CSD vertices')):continue
            d=dict(re.findall(r'(\w+)=([^\s]+)',l));b=[fl(int(v,16)) for v in d['bounds_bits'].split(',')]
            if l.startswith('font glyph'):
                r,dx,dy=font_delta(int(d['origin_return'],16),int(d['outer_return'],16),0,b)
                counts[r]+=1
                if r:
                    out=[(v-(dx if i%2==0 else dy))*3 for i,v in enumerate(b)];assert all(math.isfinite(v) for v in out);assert almost([out[2]-out[0],out[3]-out[1]],[(b[2]-b[0])*3,(b[3]-b[1])*3]);
            elif lib.menu_family(*[int(d[k],16) for k in ['site','update_return','flags']]):
                r,dx,dy=delta(3840,2160);out=[(v-(dx if i%2==0 else dy))*3 for i,v in enumerate(b)];assert all(math.isfinite(v) for v in out);panels.append((b,out))
        assert counts[8]>0 and len(panels)==8
        print('Replay sampled glyphs by mapping class:',dict(counts),'panel quads:',len(panels))
        print('First panel bounds input -> output:',panels[0]);print('Second panel bounds input -> output:',panels[4])
