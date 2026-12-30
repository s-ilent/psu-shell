"""Host checks for glyph provenance and experimental menu mapping (not a game runtime test)."""
from _repo import ROOT as _REPO_ROOT
from source_slice import host_font_queue
import ctypes as c, subprocess, tempfile
from pathlib import Path
ROOT=_REPO_ROOT
head = r'''
#include <stdint.h>
typedef uint32_t u32;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define HOST_TEST 1
#define EXPERIMENT 13
#define WORLD_DIALOGUE 0
#define WORLD_LABELS 0
#define WORLD_REFINEMENT 0
#define OWNER_SCOPE 0
#define __declspec(x)
#define __cdecl
#include "profiles/aoti_offline.h"
#include "core/trace_samples.h"
#include "core/ui_scale.h"
static u32 anchor_offset_known=1,anchor_offset_active=1;
static u32 menu_scope_active;
static char *put(char *p,const char *limit,const char *s){return p;}
static char *put_char(char *p,const char *limit,char c){return p;}
static char *hex(char *p,const char *limit,u32 n){return p;}
static char *dec(char *p,const char *limit,u32 n){return p;}
static void emit(const char* area, char *p, char *e, u32 capacity){}
static u32 floatbits(float f){union {u32 u;float f;} v;v.f=f;return v.u;}
#include "modules/geometry_policy.inc"
'''
tail = r'''
#include "modules/font_policy.inc"
void test_tag_glyph(const u32 *stack,const u32 *obj){tag_glyph(stack,obj);}
void test_identify_glyph(u32 ptr){identify_glyph(ptr);}
int test_menu_font_delta(u32 origin,u32 w,u32 h,int active,float x,float y,float xx,float yy,float *dx,float *dy){
    return menu_font_delta(origin,w,h,active,x,y,xx,yy,dx,dy);
}
int test_hud_font_delta(u32 outer,u32 w,u32 h,int active,float x,float y,float xx,float yy,float *dx,float *dy){
    return hud_font_delta(outer,w,h,active,x,y,xx,yy,dx,dy);
}
u32 result(void){return glyph_origin;}
u32 outer_result(void){return glyph_outer;}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(head+host_font_queue(ROOT)+tail);subprocess.run(['cc','-I',str(ROOT),'-shared','-fPIC','-O2',str(p/'test.c'),'-o',str(p/'test.so')],check=True)
 f=c.CDLL(str(p/'test.so'));U=c.c_uint32;F=c.c_float
 f.test_tag_glyph.argtypes=[c.POINTER(U),c.POINTER(U)];f.test_identify_glyph.argtypes=[U];f.result.restype=U
 f.test_menu_font_delta.argtypes=[U,U,U,c.c_int]+[F]*4+[c.POINTER(F)]*2;f.test_menu_font_delta.restype=c.c_int
 n=0
 for site,off,origin,outeroff,outer in [(0x4b874e,0x13c,0x5af1e9,0,0),(0x4b874e,0x13c,0x4b7a4e,0xac,0x715495),(0x4b8b78,0xd4,0x4b7984,0xa8,0x64c0ce),(0x4b8d82,0x70,0x4715aa,0,0)]:
  stack=(U*160)();obj=(U*24)();stack[0]=site+5;stack[off//4]=origin
  if outeroff:stack[(off+outeroff)//4]=outer
  obj[0x54//4]=0x100000+n*60;f.test_tag_glyph(stack,obj);f.test_identify_glyph(obj[0x54//4]);assert f.result()==(outer or origin);n+=1
 f.test_identify_glyph(0);assert f.result()==0;n+=1
 # overwriting a pool slot must replace old provenance
 stack[0]=0x4b8d87;stack[0x70//4]=0x900000;f.test_tag_glyph(stack,obj);f.test_identify_glyph(obj[0x54//4]);assert f.result()==0;n+=1
 def check(origin,w,h,active,b):
  x,y=F(),F();r=f.test_menu_font_delta(origin,w,h,active,*b,c.byref(x),c.byref(y));return r,x.value,y.value
 for o in [0x5af1e9,0x5af2b6,0x5af408]:
  assert all(abs(a-b)<0.001 for a,b in zip(check(o,3840,2160,1,(300,200,313,217)),(6,192,108)));n+=1
  for w,h,a,b in [(1280,720,1,(300,200,313,217)),(1279,1200,1,(300,200,313,217)),(3840,2160,0,(300,200,313,217)),(3840,2160,1,(1800,1000,1813,1017))]:assert check(o,w,h,a,b)[0]==0;n+=1
 assert check(0x715495,3840,2160,1,(300,200,313,217))[0]==0;n+=1
 # Direct wrapper, correct and bogus outer, slot reuse, and bottom-right transform.
 f.outer_result.restype=U
 stack=(U*200)();obj=(U*24)();obj[0x54//4]=0x100000
 stack[0]=0x4b8753;stack[0x13c//4]=0x5672ef;stack[(0x13c+0x9c)//4]=0x56f0e2
 f.test_tag_glyph(stack,obj);f.test_identify_glyph(obj[0x54//4]);assert f.result()==0x5672ef and f.outer_result()==0x56f0e2;n+=1
 stack[(0x13c+0x9c)//4]=0x401234;f.test_tag_glyph(stack,obj);f.test_identify_glyph(obj[0x54//4]);assert f.outer_result()==0;n+=1
 for outer,parent,expected in [(0x567333,0x5c9014,0x5c9014),(0x567333,0x5c908e,0x5c908e),(0x56738b,0x5c90f7,0x5c90f7),(0x56738b,0x5820e7,0x5820e7),(0x567333,0x5821e1,0x5821e1),(0x567333,0x5c90f7,0x567333),(0x56738b,0x401234,0x56738b)]:
  stack[(0x13c+0x9c)//4]=outer;stack[(0x13c+0x9c+0x10)//4]=parent
  f.test_tag_glyph(stack,obj);f.test_identify_glyph(obj[0x54//4]);assert f.outer_result()==expected;n+=1
 f.test_hud_font_delta.argtypes=f.test_menu_font_delta.argtypes;f.test_hud_font_delta.restype=c.c_int
 for origin,w,h,active,b,expected in [(0x56f0e2,3840,2160,1,(3470,1930,3483,1947),7),(0x56f0e2,3840,2160,1,(300,200,313,217),0),(0x56f0e2,1280,720,1,(1100,600,1113,617),0),(0x56f0e2,3840,2160,0,(3470,1930,3483,1947),0),(0x567333,3840,2160,1,(3470,1930,3483,1947),0)]:
  x,y=F(),F();r=f.test_hud_font_delta(origin,w,h,active,*b,c.byref(x),c.byref(y));assert r==expected
  if r:assert abs(x.value-2368)<.001 and abs(y.value-1332)<.001
  n+=1
 print(n,'glyph provenance / experimental mapping checks PASS')
