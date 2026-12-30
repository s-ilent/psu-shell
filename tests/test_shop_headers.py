"""Replay shop title and currency geometry from the supplied v0.17 trace."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
from pathlib import Path
import ctypes as c, subprocess,tempfile,csv,ast
s=source();part=s[s.index('static int menu_delta'):s.index('static int bubble_anchor_current')].replace('static int ','int ')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text('typedef unsigned int u32;\n'+part)
 subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-shared','-fPIC','-O2',str(p/'t.c'),'-o',str(p/'t.so')],check=True)
 f=c.CDLL(str(p/'t.so')); U=c.c_uint32; F=c.c_float; P=c.POINTER(F)
 f.shop_header_side.argtypes=[U]*3;f.shop_header_font.argtypes=[U]*2;f.shop_header_delta.argtypes=[U,U,U,c.c_int]+[F]*4+[P]*2
 n=0
 for r in csv.DictReader(open(_REPO_ROOT/'evidence/coverage/historical-v018/run-02.csv')):
  if r['kind']=='font glyph': side=f.shop_header_font(int(r['origin'],16),int(r['outer'],16))
  elif r['kind']=='CSD vertices':side=f.shop_header_side(int(r['site'],16),int(r['update'],16),int(r['flags'],16))
  else:continue
  if not side:continue
  b=ast.literal_eval(r['example_bounds']);dx,dy=F(),F();assert f.shop_header_delta(side,3840,2160,1,*b,c.byref(dx),c.byref(dy)) in (8,12)
  out=[(v-(dx.value if i%2==0 else dy.value))*3 for i,v in enumerate(b)]
  assert 0<=out[0]<out[2]<=3840 and 0<=out[1]<out[3]<=2160;n+=1
 assert n==8,n
 for w,h in [(1280,720),(3840,4320),(640,480)]:
  dx,dy=F(),F();assert not f.shop_header_delta(1,w,h,1,288,162,300,192,c.byref(dx),c.byref(dy));n+=1
 assert f.shop_header_side(0x59f380,0x59eba4,0x10000004)==0
 assert f.shop_header_font(0x5672ef,0x5fc146)==0
 print(n+2,'shop header mapping and scope checks PASS')
