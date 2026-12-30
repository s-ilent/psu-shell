"""Native-independent tests of the actual affine mapping and glyph provenance."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
import ctypes as c, subprocess, tempfile, re, struct, sys
from pathlib import Path
s=source()
part=s[s.index('static int menu_delta'):s.index('static const u32 menu_outer')].replace('static int ','int ')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text('typedef unsigned int u32;\n'+part)
 subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-shared','-fPIC','-O2',str(p/'t.c'),'-o',str(p/'t.so')],check=True)
 f=c.CDLL(str(p/'t.so')); U=c.c_uint32; F=c.c_float; P=c.POINTER(F)
 f.bubble_delta.argtypes=[U,U,F,F,P,P];f.title_delta.argtypes=[U,U,c.c_int]+[F]*4+[P,P];n=0
 for w,h in [(1920,1080),(2560,1440),(3840,2160)]:
  sx=w/1280;sy=h/720
  for ax,ay in [(w/2,h/2),(100,100),(w-20,h-20),(0,0),(w*.54,h*.46)]:
   dx,dy=F(),F();assert f.bubble_delta(w,h,ax,ay,c.byref(dx),c.byref(dy))==11
   for x,y in [(ax,ay),(ax-40,ay-32),(ax+45,ay+4)]:
    assert abs((x-dx.value)*sx-(ax+(x-ax)*sx))<.001
    assert abs((y-dy.value)*sy-(ay+(y-ay)*sy))<.001;n+=1
  for ax,ay in [(float('nan'),0),(0,float('inf')),(w*3,h)]:
   assert f.bubble_delta(w,h,ax,ay,c.byref(dx),c.byref(dy))==0;n+=1
  ox=(w-1280)*.075;oy=(h-720)*.075
  x=w-ox-270;y=oy+40
  assert f.title_delta(w,h,1,x,y,x+220,y+30,c.byref(dx),c.byref(dy))==12
  assert abs((w-ox-dx.value)*sx-w)<.001
  assert f.title_delta(w,h,1,100,100,200,120,c.byref(dx),c.byref(dy))==0;n+=2
 for w,h in [(1280,720),(1279,1200),(640,480)]:
  assert not f.bubble_delta(w,h,100,100,c.byref(dx),c.byref(dy));n+=1
 print(n,'world label transform and guard cases PASS')
