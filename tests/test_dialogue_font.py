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
 p=Path(d);(p/'test.c').write_text('typedef unsigned int u32;\n#define COUNT(x) (sizeof(x)/sizeof((x)[0]))\n#define HOST_TEST 1\n#define WORLD_LABELS 1\n#define WORLD_REFINEMENT 1\n#define WORLD_DIALOGUE 1\nstatic float bubble_x,bubble_y,move_x=1550,move_y=700;static u32 bubble_valid=1,move_valid=1;\n#define EXPERIMENT 13\nstatic u32 menu_scope_active;\nstatic int creation_valid=1;\nstatic int creation_current_anchor(u32 p,float *x,float *y){if(!creation_valid)return 0;*x=219;*y=378;return 1;}\nvoid set_creation_valid(int v){creation_valid=v;}\nstatic int input_valid=0;\nstatic int creation_input_anchor(float *x,float *y){return input_valid&&creation_current_anchor(0,x,y);}\nvoid set_input_valid(int v){input_valid=v;}\n'+menu+part+'\nu32 result(void){return glyph_origin;} u32 outer_result(void){return glyph_outer;} u32 anchor_kind(void){return glyph_bubble;} float anchor_x(void){return glyph_ax;} float anchor_y(void){return glyph_ay;}\n');subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-shared','-fPIC','-O2',str(p/'test.c'),'-o',str(p/'test.so')],check=True)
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
 # Recursive layout: exact parent frame, three approved producers, rejection cases.
 for parent,outer,expected in [(0x5672ef,0x584e35,1),(0x5672ef,0x584f5c,1),(0x5672ef,0x587b48,1),(0x5672ef,0x56f0e2,0),(0x5672ee,0x584e35,0),(0,0,0)]:
  stack=(U*256)();obj=(U*24)();obj[0x54//4]=0x100000;stack[0]=0x4b8753;stack[0x13c//4]=0x4b8468;stack[(0x13c+0x140)//4]=parent;stack[(0x13c+0x140+0x9c)//4]=outer
  f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.result()==0x4b8468 and f.anchor_kind()==expected and f.outer_result()==(outer if expected else 0);n+=1
 # Map parents must survive enqueue/draw, without inheriting bubble policy.
 for outer in (0x5d36a8,0x5d3749,0x5d37eb):
  for parent in (0x5672ef,0x5672ee):
   stack=(U*256)();obj=(U*24)();obj[0x54//4]=0x100000;stack[0]=0x4b8753;stack[0x13c//4]=0x4b8468;stack[(0x13c+0x140)//4]=parent;stack[(0x13c+0x140+0x9c)//4]=outer
   f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.result()==0x4b8468 and f.anchor_kind()==0 and f.outer_result()==(outer if parent==0x5672ef else 0);n+=1
 # Script text uses the physical position in the original layout parameter block.
 import struct
 for ax,ay,kind in [(1326.,984.,3),(float('nan'),984.,0),(1326.,-1.,0)]:
  stack=(U*256)();obj=(U*24)();obj[0x54//4]=0x100000;stack[0]=0x4b8753;stack[0x13c//4]=0x5fc146
  stack[(0x13c+8)//4]=struct.unpack('<I',struct.pack('<f',ax))[0];stack[(0x13c+12)//4]=struct.unpack('<I',struct.pack('<f',ay))[0]
  f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.anchor_kind()==kind
  if kind: assert f.anchor_x()==ax and f.anchor_y()==ay
  n+=1
 # Character-edit helper: two direct anchors and two pre-centered producers.
 for parent,ax,ay,expected in [(0x5a962e,39.5,85.,4),(0x5a979d,200.,300.,4),(0x5ab63a,80.,140.,4),(0x5ab8be,80.,140.,4),(0x5a962f,80.,140.,0),(0x5a962e,float('nan'),140.,4)]:
  stack=(U*256)();obj=(U*24)();obj[0x54//4]=0x100000;stack[0]=0x4b8753;stack[0x13c//4]=0x4b7a94
  stack[(0x13c+0x5c)//4]=parent;stack[(0x13c+8)//4]=struct.unpack('<I',struct.pack('<f',ax))[0];stack[(0x13c+12)//4]=struct.unpack('<I',struct.pack('<f',ay))[0]
  if parent in (0x5ab63a,0x5ab8be):
   stack[(0x13c+0xc0)//4]=struct.unpack('<I',struct.pack('<f',ax+24))[0];stack[(0x13c+0xc4)//4]=struct.unpack('<I',struct.pack('<f',ay+9))[0]
  f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.anchor_kind()==expected
  assert f.outer_result()==(parent if parent in (0x5a962e,0x5a979d,0x5ab63a,0x5ab8be) else 0)
  if expected:assert f.anchor_x()==219 and f.anchor_y()==378
  n+=1
 f.set_creation_valid(0);f.tag_glyph(stack,obj);f.identify_glyph(obj[0x54//4]);assert f.anchor_kind()==0;n+=1
 # All six input producers inherit a snapshot of the editor anchor only in name mode.
 f.set_creation_valid(1)
 for origin in (0x4c18c3,0x4c195f,0x4c1bb5,0x4c1c1d,0x4c1d49,0x4c1df5,0x4c1d4a):
  stack=(U*256)();obj=(U*24)();obj[0x54//4]=0x100000;stack[0]=0x4b8753;stack[0x13c//4]=origin
  for enabled in (0,1):
   f.set_input_valid(enabled);f.tag_glyph(stack,obj);f.set_input_valid(0);f.identify_glyph(obj[0x54//4]);assert f.anchor_kind()==(5 if enabled and origin!=0x4c1d4a else 0)
   if f.anchor_kind():assert f.anchor_x()==219 and f.anchor_y()==378
   n+=1
 print(n,'glyph provenance / experimental mapping checks PASS (including 6 new recursive cases)')
