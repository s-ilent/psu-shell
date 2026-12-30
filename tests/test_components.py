"""Host checks for v0.13 mapping against v0.12 geometry samples; not live game parity."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import ctypes as c, subprocess, tempfile, struct, re, sys
ROOT=_REPO_ROOT
# Compile the production geometry policy with its real native profile. Keep
# native adapter globals in the host harness, and export only the tested API.
source = r'''
#include <stdint.h>
typedef uint32_t u32;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define WORLD_DIALOGUE 1
#include "profiles/aoti_offline.h"
#include "core/ui_scale.h"
static u32 anchor_offset_known=1,anchor_offset_active=1;
#include "modules/geometry_policy.inc"
int test_centered_family(u32 site,u32 update,u32 vt,u32 selectable){
    return centered_family(site,update,vt,selectable);
}
int test_centered_bounds(u32 w,u32 h,float x,float y,float xx,float yy){
    return centered_bounds(w,h,x,y,xx,yy);
}
int test_center_delta(u32 w,u32 h,float *dx,float *dy){
    return center_delta(w,h,dx,dy);
}
int test_expanded_top_left(u32 w,u32 h,int active,float x,float y,float xx,float yy,float *dx,float *dy){
    return expanded_top_left(w,h,active,x,y,xx,yy,dx,dy);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d); (p/'test.c').write_text(source)
 subprocess.run(['cc','-shared','-fPIC','-O2','-I',str(ROOT),str(p/'test.c'),'-o',str(p/'test.so')],check=True)
 lib=c.CDLL(str(p/'test.so')); U=c.c_uint32; F=c.c_float; P=c.POINTER(F)
 lib.test_centered_family.argtypes=[U]*4;lib.test_centered_bounds.argtypes=[U,U]+[F]*4;lib.test_center_delta.argtypes=[U,U,P,P];lib.test_expanded_top_left.argtypes=[U,U,c.c_int]+[F]*4+[P,P]
 n=0
 for update in (0x5736b6,0x573705,0x573736,0x573d1b,0x5734d0):
  for vt in (0x8b7504,0x8b78d4,0x8b7f5c,0x8bfdac,0x8b6f9c):
   assert bool(lib.test_centered_family(0x5737b0,update,vt,1))==(update!=0x5734d0 and vt in (0x8b7504,0x8b78d4,0x8b7f5c));n+=1
 for match in (0,1):
  assert lib.test_centered_family(0x574f79,0x574f13,0,match)==match;n+=1
 for w,h in ((1920,1080),(2560,1440),(3840,2160)):
  dx,dy=F(),F(); assert lib.test_center_delta(w,h,c.byref(dx),c.byref(dy))==10
  assert lib.test_centered_bounds(w,h,w/2-50,h/2-20,w/2+50,h/2+20);n+=1
  assert not lib.test_centered_bounds(w,h,100,100,130,130);n+=1
  assert abs((w/2-dx.value)*(w/1280)-w/2)<.001;n+=1
 print(n,'component classification and center checks PASS')
 if len(sys.argv)>1:
  lines=Path(sys.argv[1]).read_text().splitlines(); classes={};counts={}
  for line in lines:
   if line.startswith('['):
    end=line.find('] ')
    if end>1:line=line[end+2:]
   f=dict(re.findall(r'(\w+)=([^ ]+)',line))
   if line.startswith('selectable window'):
    classes[int(f['project'],16)]=(int(f['vtable'],16),int(f['eligible']))
   if not line.startswith('CSD vertices'):continue
   site,update,project=[int(f[k],16) for k in ('site','update_return','project')]
   vt,sel=classes.get(project,(0,0));b=[struct.unpack('!f',bytes.fromhex(x[2:]))[0] for x in f['bounds_bits'].split(',')]
   if int(f['transform'])!=0 or not lib.test_centered_family(site,update,vt,sel) or not lib.test_centered_bounds(3840,2160,*b):continue
   dx,dy=F(),F();assert lib.test_center_delta(3840,2160,c.byref(dx),c.byref(dy))==10
   out=[(v-d)*3 for v,d in zip(b,(dx.value,dy.value)*2)];assert abs((out[2]-out[0])-(b[2]-b[0])*3)<.001
   counts[update]=counts.get(update,0)+1
  assert counts.get(0x573705,0)>0
  print('Previously unscaled central quads addressed in v0.12 capture:',{hex(k):v for k,v in counts.items()})
