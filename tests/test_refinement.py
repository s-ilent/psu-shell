"""Replay recorded mission quads; move and stale-anchor mapping guards. No live game required."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
from pathlib import Path
import ctypes as c, subprocess, tempfile, re, struct, sys
s=source()
part=s[s.index('static int menu_delta'):s.index('static const u32 menu_outer')].replace('static int ','int ')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text('typedef unsigned int u32;\n'+part)
 subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-shared','-fPIC','-O2',str(p/'t.c'),'-o',str(p/'t.so')],check=True)
 f=c.CDLL(str(p/'t.so'));U=c.c_uint32;F=c.c_float;P=c.POINTER(F)
 f.mission_delta.argtypes=[U,U,c.c_int]+[F]*4+[P,P];f.bubble_anchor_current.argtypes=[F]*4;f.bubble_delta.argtypes=[U,U,F,F,P,P];f.mission_project.argtypes=[U,U];f.mission_font.argtypes=[U];f.move_site.argtypes=[U]
 dx,dy=F(),F();n=0
 for w,h in [(1920,1080),(2560,1440),(3840,2160)]:
  scale=w/1280; native_x=905;native_y=91; x=native_x+(w-1280)*(591/640-.075);y=native_y+(h-720)*.075
  assert f.mission_delta(w,h,1,x,y,x+224,y+250,c.byref(dx),c.byref(dy))==14
  assert abs((x-dx.value)*scale-native_x*scale)<.001 and abs((y-dy.value)*scale-native_y*scale)<.001;n+=1
  assert not f.mission_delta(w,h,1,0,0,20,20,c.byref(dx),c.byref(dy));n+=1
  assert f.bubble_delta(w,h,w*.4,h*.3,c.byref(dx),c.byref(dy))==11
  assert abs((w*.4-dx.value)*scale-w*.4)<.001 and abs((h*.3-dy.value)*scale-h*.3)<.001;n+=1
 for w,h,a in [(1280,720,1),(1920,1200,1),(3840,2160,0)]:
  assert not f.mission_delta(w,h,a,w*.8,200,w*.85,300,c.byref(dx),c.byref(dy));n+=1
 for ax,ay,cx,cy,result in [(2163.6,1018.8,2164,1018,1),(1804,513,2851,1074,0),(float('nan'),0,100,100,0)]:
  assert f.bubble_anchor_current(ax,ay,cx,cy)==result;n+=1
 for site in [0x50bcad,0x50bcc3,0x50bcd9,0x50bcef,0x50bce0]:assert bool(f.move_site(site))==(site!=0x50bce0);n+=1
 print(n,'refinement mapping/guard tests PASS')
 if len(sys.argv)>1:
  count=0
  for line in Path(sys.argv[1]).read_text().splitlines():
   if 'bounds_bits=' not in line:continue
   d=dict(re.findall(r'(\w+)=([^\s]+)',line));site=int(d.get('site','0'),16);update=int(d.get('update_return','0'),16);outer=int(d.get('outer_return','0'),16)
   if not (line.startswith('CSD vertices') and f.mission_project(site,update) or line.startswith('font glyph') and f.mission_font(outer) or line.startswith('raw vertices') and site==0x5738e8):continue
   b=[struct.unpack('!f',bytes.fromhex(x[2:]))[0] for x in d['bounds_bits'].split(',')]
   assert f.mission_delta(3840,2160,1,*b,c.byref(dx),c.byref(dy))==14,(site,b)
   out=[(v-delta)*3 for v,delta in zip(b,[dx.value,dy.value]*2)]
   assert 0<=out[0]<=out[2]<=3840 and 0<=out[1]<=out[3]<=2160,(site,out)
   assert abs(out[2]-out[0]-(b[2]-b[0])*3)<.001 and abs(out[3]-out[1]-(b[3]-b[1])*3)<.001;count+=1
  print(count,'recorded mission bounds replayed, all remain on-screen; not native 720p parity')
