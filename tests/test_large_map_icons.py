"""Test the real high-atlas queue transform using native constructor record fixtures."""
from _repo import ROOT as _REPO_ROOT
import ctypes as c, struct, tempfile, subprocess
from pathlib import Path
from source_view import source
from source_slice import declaration_range
s=source(); menu=s[s.index('static int menu_delta'):s.index('static int menu_family')]
part=declaration_range(s, 'typedef struct {u32 kind,w,h;float dx,dy;} OwnerTransform;',
                       'static int map_menu_icon')
# The physical-anchor helper is not used by this test.
part=part[:part.index('static int physical_anchor_transform')]+part[part.index('static int safe_area_transform'):]
U=c.c_uint32; A=U*104; Q=U*(255*12); P=c.POINTER(U)
def bits(f):return struct.unpack('<I',struct.pack('<f',f))[0]
def fl(u):return struct.unpack('<f',struct.pack('<I',u))[0]
ids=(1124,1125,1125,1124,1121,1122,1123)
xy=((254,10),(4,93),(538,93),(254,208),(4,208),(165,208),(328,208))
scales=((1,1),(1,1),(-1,1),(1,-1),(1,1),(1,1),(1,1))
with tempfile.TemporaryDirectory() as d:
 d=Path(d);(d/'t.c').write_text('typedef unsigned int u32;\n#include "ui_scale.h"\n'+menu+part+'\nunsigned apply(const u32 *obj,u32 *r,u32 a,u32 b,u32 w,u32 h,int safe){return map_large_icon_records(obj,r,a,b,w,h,safe);}\nvoid scale(u32 p){ui_scale_percent=p;}\n')
 subprocess.run(['cc','-O2','-shared','-fPIC','-I',str(_REPO_ROOT/'core'),str(d/'t.c'),'-o',str(d/'t.so')],check=True)
 f=c.CDLL(str(d/'t.so'));f.apply.argtypes=[P,P,U,U,U,U,c.c_int];f.apply.restype=U;f.scale.argtypes=[U]
 n=0
 def ck(v):
  global n
  assert v;n+=1
 def fixture(w,h,start,num):
  obj=A();q=Q(*([0x7f812345]*(255*12)));obj[0]=0x8c2cb8;dx=(w-1280)*.075;dy=(h-720)*.075
  obj[14]=bits(dx+97);obj[15]=bits(dy+87)
  for i,(id,(x,y),(sx,sy)) in enumerate(zip(ids,xy,scales)):
   record=[id,0xffffffff,bits(dx+97+x),bits(dy+87+y),bits(sx),bits(sy),0,0,bits(9999),bits(9999),0xc10fd70a,0]
   for j,v in enumerate(record):
    obj[18+i*12+j]=v
    if i<num:q[(start+i)*12+j]=v
  return obj,q
 for w,h in [(1281,721),(1366,768),(1601,901),(1600,900),(1920,1080),(2560,1440),(3841,2161),(3840,2160),(7680,4320)]:
  for pct in range(50,101):
   f.scale(pct);k=pct/100;sx=w/1280;sy=h/720;dx=(w-1280)*.075;dy=(h-720)*.075
   for start in (0,20,248,249,250,251,252,253,254):
    num=min(255-start,7);obj,q=fixture(w,h,start,num);orig=bytes(obj);pre=bytes(q);end=start+num
    # Unrelated trailing entry must remain unmodified even if the text pass appends one.
    if end<255:end+=1
    ck(f.apply(obj,q,start,end,w,h,1)==num);ck(bytes(obj)==orig);ck(bytes(q)[:start*48]==pre[:start*48]);ck(bytes(q)[(start+num)*48:]==pre[(start+num)*48:])
    for i in range(num):
     rec=list(q[(start+i)*12:(start+i+1)*12]);src=list(obj[18+i*12:18+(i+1)*12]);ck(rec[:2]==src[:2] and rec[10:]==src[10:]);
     for j in range(2,10):
      axis=j%2;ext=(w,h)[axis];ref=(1280,720)[axis];delta=(dx,dy)[axis];s=(sx,sy)[axis];v=fl(src[j]);expected=ext*.075+((v-delta)*s-ext*.075)*k if j in (2,3,6,7) else v*s*k
      ck(abs(fl(rec[j])-expected)<max(.004,abs(expected)*1e-6))
    before=bytes(q);again=f.apply(obj,q,start,end,w,h,1);ck(again==(num if before==pre else 0));ck(bytes(q)==before)
 f.scale(75)
 for bad in range(12):
  obj,q=fixture(3840,2160,5,7);w,h,safe,start,count=3840,2160,1,5,12
  if bad==0:obj[0]=0x8bb904
  elif bad==1:q[5*12+1]^=1
  elif bad==2:obj[18+6*12]=q[11*12]=1124
  elif bad==3:obj[18+6*12+4]=q[11*12+4]=0x7fc00000
  elif bad==4:safe=0
  elif bad==5:w,h=1280,720
  elif bad==6:w,h=1279,1200
  elif bad==7:count=256
  elif bad==8:count=start
  elif bad==9:start=255
  elif bad==10:count=11
  elif bad==11:obj[18+1]^=1
  before=bytes(q);ck(not f.apply(obj,q,start,count,w,h,safe));ck(bytes(q)==before)
 print(n,'large-map icon coordinate, mirror, queue isolation and rejection checks PASS')
