"""Actual C anchor selection and transform; no live object/stack claims."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
from pathlib import Path
import ctypes as c, subprocess, tempfile, math
s=source();part=s[s.index('static int menu_delta'):s.index('static const u32 menu_outer')].replace('static int ','int ')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text('typedef unsigned int u32;\n#define WORLD_DIALOGUE 1\n'+part)
 subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-shared','-fPIC','-O2',str(p/'t.c'),'-o',str(p/'t.so')],check=True)
 f=c.CDLL(str(p/'t.so'));U=c.c_uint32;F=c.c_float;P=c.POINTER(F)
 f.choose_dialogue_anchor.argtypes=[U]*4+[F]*6+[P]*2;f.bubble_delta.argtypes=[U,U,F,F,P,P]
 n=0
 for w,h in [(1920,1080),(2560,1440),(3840,2160)]:
  cx,cy=w*.5,h*.5;px,py=cx+25,cy+60;ax,ay=cx-15,cy-20
  for kind,flags,pair,smooth,mode,expect in [(1,0,(px,py),(ax,ay),2,(cx,cy)),(3,0,(px,py),(ax,ay),1,(ax,ay)),(1,2,(px,py),(ax,ay),1,(ax,ay)),(1,0,(float('nan'),py),(ax,ay),1,(ax,ay)),(1,0,(w+1,py),(ax,ay),1,(ax,ay)),(1,0,(px+400,py),(ax,ay),2,(cx,cy)),(1,0,(px+400,py),(ax-500,ay),2,(cx,cy)),(1,0,(px,py),(float('nan'),ay),2,(cx,cy))]:
   x,y,dx,dy=F(),F(),F(),F();assert f.choose_dialogue_anchor(w,h,kind,flags,*pair,cx,cy,*smooth,c.byref(x),c.byref(y))==mode
   assert abs(x.value-expect[0])<.001 and abs(y.value-expect[1])<.001;n+=1
   assert f.bubble_delta(w,h,x,y,c.byref(dx),c.byref(dy))==11
   # Body, arrow, and text share a fixed projected anchor and scale their relative displacement equally.
   for a,b in [(x.value,y.value),(cx-120,cy-30),(cx+90,cy+15)]:
    assert abs((a-dx.value)*w/1280-(x.value+(a-x.value)*w/1280))<.001
    assert abs((b-dy.value)*h/720-(y.value+(b-y.value)*h/720))<.001;n+=1
 for bad in (float('nan'),float('inf'),10000):
  x,y=F(),F();assert f.choose_dialogue_anchor(3840,2160,1,0,100,100,bad,100,100,100,c.byref(x),c.byref(y))==0;n+=1
 # Replay the two recorded states and the intervening animated layout.
 # At 4K the old 256px threshold changed the pivot discontinuously.
 px,py=1962.242,904.705;ax,ay=1768.,522.
 previous=None
 for i in range(101):
  t=i/100;cx=ax+(px-ax)*t;cy=ay+(py-ay)*t
  x,y,dx,dy=F(),F(),F(),F()
  assert f.choose_dialogue_anchor(3840,2160,1,0x34,px,py,cx,cy,ax,ay,c.byref(x),c.byref(y))==2
  assert abs(x.value-cx)<.001 and abs(y.value-cy)<.001
  assert f.bubble_delta(3840,2160,x,y,c.byref(dx),c.byref(dy))==11
  transformed=((cx+20-dx.value)*3,(cy+20-dy.value)*3)
  if previous:assert abs(transformed[0]-previous[0])<2.0 and abs(transformed[1]-previous[1])<4.0
  previous=transformed;n+=1
 print(n,'dialogue anchor and shared geometry mapping checks PASS')
