from _repo import ROOT as _REPO_ROOT
from source_view import source
from pathlib import Path
import ctypes as c, subprocess, tempfile, re, struct, sys
s=source()
part=s[s.index('static int menu_delta'):s.index('static const u32 menu_outer')].replace('static int ','int ')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text('typedef unsigned int u32;\n'+part)
 subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-shared','-fPIC','-O2',str(p/'test.c'),'-o',str(p/'test.so')],check=True)
 lib=c.CDLL(str(p/'test.so'));U=c.c_uint32;F=c.c_float;P=c.POINTER(F);n=0
 lib.expanded_top_left.argtypes=[U,U,c.c_int]+[F]*4+[P,P];lib.expanded_panel.argtypes=[U]*4;lib.expanded_font.argtypes=[U,U];lib.center_delta.argtypes=[U,U,P,P]
 for w,h in [(1920,1080),(2560,1440),(3840,2160)]:
  dx,dy=F(),F(); ox=(w-1280)*.075;oy=(h-720)*.075
  assert lib.expanded_top_left(w,h,1,ox+48,oy+54,ox+340,oy+250,c.byref(dx),c.byref(dy))==8
  assert abs(dx.value-ox)<.001 and abs(dy.value-oy)<.001;n+=1
  assert not lib.expanded_top_left(w,h,1,w*.8,h*.2,w*.85,h*.3,c.byref(dx),c.byref(dy));n+=1
  assert not lib.expanded_top_left(w,h,0,ox+48,oy+54,ox+340,oy+250,c.byref(dx),c.byref(dy));n+=1
  assert lib.center_delta(w,h,c.byref(dx),c.byref(dy))==10 and dx.value==(w-1280)/2 and dy.value==(h-720)/2;n+=1
 for w,h in [(1280,720),(1920,1200),(0,0)]:
  assert not lib.center_delta(w,h,c.byref(dx),c.byref(dy));n+=1
  assert not lib.expanded_top_left(w,h,1,288,199,300,300,c.byref(dx),c.byref(dy));n+=1
 for site,update,vt,eligible,result in [(0x5737b0,0x573705,0x8bfdac,1,1),(0x5737b0,0x573705,0x8bfdac,0,0),(0x5737b0,0x59bfab,0,0,1),(0x5737b0,0x59c07d,0,0,1),(0x581f65,0x581f09,0,0,1),(0x64a65a,0x64a62a,0,0,0),(0x5737b0,0x573736,0,0,0)]:
  assert lib.expanded_panel(site,update,vt,eligible)==result;n+=1
 for outer in [0x5b1a39,0x59c19d,0x58209e,0x5c8fe2,0x5c904b,0x587b48]:
  assert bool(lib.expanded_font(0x5672ef,outer))==(outer!=0x587b48);assert not lib.expanded_font(0,outer);n+=2
 print(n,'expanded mapping/guard tests PASS')
 if len(sys.argv)>1:
  runs=[]
  for l in Path(sys.argv[1]).read_text().splitlines():
   if l.startswith('['):
    end=l.find('] ')
    if end>1:l=l[end+2:]
   if l.startswith('PSU UI trace'):runs.append([])
   if l.startswith('CSD vertices site=0x005737B0 ') and 'update_return=0x005736B6 ' in l:
    runs[-1].append([struct.unpack('!f',bytes.fromhex(x[2:]))[0] for x in re.search('bounds_bits=([^ ]+)',l)[1].split(',')])
  assert len(runs)==3 and len(runs[1])==len(runs[2])==4
  lib.center_delta(3840,2160,c.byref(dx),c.byref(dy))
  err=max(abs((a-d)*3-b*3) for x,y in zip(runs[1],runs[2]) for a,b,d in zip(x,y,[dx.value,dy.value]*2))
  assert err<.001;print('4 native loading-panel comparisons PASS; max error',err)
