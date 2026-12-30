"""Host checks for glyph provenance and experimental menu mapping (not a game runtime test)."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
import ctypes as c, subprocess, tempfile
from pathlib import Path
s=source().replace('#include "../core/trace_samples.h"','')
menu=s[s.index('static int menu_delta'):s.index('static u32 menu_scope_depth')];part=s[s.index('static const u32 glyph_sites'):s.index('static unsigned font_samples')]
part=part[:part.index('static __declspec(naked) void hook_glyph_queue')]+part[part.index('static __declspec(noinline) void __cdecl identify_glyph'):]
part=part[:part.index('static unsigned enqueue_seen')]+ 'static void log_enqueue(u32 a,u32 b,u32 c){}\n'+part[part.index('static u32 glyph_hash'):];part=part.replace('COUNT(wrapper_returns)','(sizeof(wrapper_returns)/sizeof(wrapper_returns[0]))')
part=part.replace('__declspec(noinline) ','').replace('__cdecl ','').replace('static void tag_glyph','void tag_glyph').replace('static void identify_glyph','void identify_glyph').replace('static int menu_font_delta','int menu_font_delta').replace('static int hud_font_delta','int hud_font_delta')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text('typedef unsigned int u32;\n#define COUNT(x) (sizeof(x)/sizeof((x)[0]))\n#define HOST_TEST 1\n#define WORLD_LABELS 1\n#define WORLD_REFINEMENT 1\nstatic float bubble_x,bubble_y,move_x=1550,move_y=700;static u32 bubble_valid=1,move_valid=1;\n#define EXPERIMENT 13\nstatic u32 menu_scope_active;\n'+menu+part+'\nu32 result(void){return glyph_origin;} u32 outer_result(void){return glyph_outer;} u32 anchor_kind(void){return glyph_bubble;} float anchor_x(void){return glyph_ax;} float anchor_y(void){return glyph_ay;}\n');subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-shared','-fPIC','-O2',str(p/'test.c'),'-o',str(p/'test.so')],check=True)
 f=c.CDLL(str(p/'test.so'));U=c.c_uint32;F=c.c_float
 f.tag_glyph.argtypes=[c.POINTER(U),c.POINTER(U)];f.identify_glyph.argtypes=[U];f.result.restype=U
 f.menu_font_delta.argtypes=[U,U,U,c.c_int]+[F]*4+[c.POINTER(F)]*2;f.menu_font_delta.restype=c.c_int
 n=0
 stack=(U*160)();obj=(U*24)();stack[0]=0x4b874e+5;stack[0x13c//4]=0x4b7ae1;stack[(0x13c+0x60)//4]=0x6485d8;obj[0x54//4]=0x12345000
 f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.outer_result()==0x6485d8;n+=1
 f.anchor_x.restype=F;f.anchor_y.restype=F
 stack[0x13c//4]=0x4b7a94;stack[(0x13c+0x5c)//4]=0x50ba98
 f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.outer_result()==0x50ba98 and f.anchor_kind()==2 and f.anchor_x()==1550 and f.anchor_y()==700;n+=1
 stack[(0x13c+0x5c)//4]=0x50ba99;f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.outer_result()==0 and f.anchor_kind()==0;n+=1
 stack[0x13c//4]=0x5672ef;stack[(0x13c+0x9c)//4]=0x587b48;f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.outer_result()==0x587b48 and f.anchor_kind()==1;n+=1
 stack[0x13c//4]=0x4b7ae1;stack[(0x13c+0x60)//4]=0x6485d9;f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.outer_result()==0;n+=1
 for site,off,origin,outeroff,outer in [(0x4b874e,0x13c,0x5af1e9,0,0),(0x4b874e,0x13c,0x4b7a4e,0xac,0x715495),(0x4b8b78,0xd4,0x4b7984,0xa8,0x64c0ce),(0x4b8d82,0x70,0x4715aa,0,0)]:
  stack=(U*160)();obj=(U*24)();stack[0]=site+5;stack[off//4]=origin
  if outeroff:stack[(off+outeroff)//4]=outer
  obj[0x54//4]=0x100000+n*60;f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.result()==(outer or origin);n+=1
 f.identify_glyph(0);assert f.result()==0;n+=1
 # overwriting a pool slot must replace old provenance
 stack[0]=0x4b8d87;stack[0x70//4]=0x900000;f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.result()==0;n+=1
 def check(origin,w,h,active,b):
  x,y=F(),F();r=f.menu_font_delta(origin,w,h,active,*b,c.byref(x),c.byref(y));return r,x.value,y.value
 for o in [0x5af1e9,0x5af2b6,0x5af408]:
  assert all(abs(a-b)<0.001 for a,b in zip(check(o,3840,2160,1,(300,200,313,217)),(6,192,108)));n+=1
  for w,h,a,b in [(1280,720,1,(300,200,313,217)),(1279,1200,1,(300,200,313,217)),(3840,2160,0,(300,200,313,217)),(3840,2160,1,(1800,1000,1813,1017))]:assert check(o,w,h,a,b)[0]==0;n+=1
 assert check(0x715495,3840,2160,1,(300,200,313,217))[0]==0;n+=1
 # Direct wrapper, correct and bogus outer, slot reuse, and bottom-right transform.
 f.outer_result.restype=U
 stack=(U*200)();obj=(U*24)();obj[0x54//4]=0x100000
 stack[0]=0x4b8753;stack[0x13c//4]=0x5672ef;stack[(0x13c+0x9c)//4]=0x56f0e2
 f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.result()==0x5672ef and f.outer_result()==0x56f0e2;n+=1
 stack[(0x13c+0x9c)//4]=0x401234;f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.outer_result()==0;n+=1
 for outer,parent,expected in [(0x567333,0x5c9014,0x5c9014),(0x567333,0x5c908e,0x5c908e),(0x56738b,0x5c90f7,0x5c90f7),(0x56738b,0x5820e7,0x5820e7),(0x567333,0x5821e1,0x5821e1),(0x567333,0x5c90f7,0x567333),(0x56738b,0x401234,0x56738b)]:
  stack[(0x13c+0x9c)//4]=outer;stack[(0x13c+0x9c+0x10)//4]=parent
  f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.outer_result()==expected;n+=1
 f.hud_font_delta.argtypes=f.menu_font_delta.argtypes;f.hud_font_delta.restype=c.c_int
 for origin,w,h,active,b,expected in [(0x56f0e2,3840,2160,1,(3470,1930,3483,1947),7),(0x56f0e2,3840,2160,1,(300,200,313,217),0),(0x56f0e2,1280,720,1,(1100,600,1113,617),0),(0x56f0e2,3840,2160,0,(3470,1930,3483,1947),0),(0x567333,3840,2160,1,(3470,1930,3483,1947),0)]:
  x,y=F(),F();r=f.hud_font_delta(origin,w,h,active,*b,c.byref(x),c.byref(y));assert r==expected
  if r:assert abs(x.value-2368)<.001 and abs(y.value-1332)<.001
  n+=1
 print(n,'glyph provenance / experimental mapping checks PASS')
