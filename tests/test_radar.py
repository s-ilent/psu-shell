"""Host tests execute the actual small-radar mapping helpers. Recorded 4K mask
bounds are stored as fixtures; target layout is derived, not a native frame match."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
import ctypes as c, tempfile, subprocess, math
from pathlib import Path
s=source();part=s[s.index('static int radar_delta'):s.index('#if RADAR_REFINEMENT',s.index('static int radar_delta'))].replace('static int ','int ').replace('static u32 ','u32 ')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text('typedef unsigned int u32;\n'+part+'\nvoid set_scale(unsigned p){ui_scale_percent=p;}\n')
 subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-shared','-fPIC','-O2',str(p/'t.c'),'-o',str(p/'t.so')],check=True)
 f=c.CDLL(str(p/'t.so'));U=c.c_uint32;F=c.c_float;P=c.POINTER(F);A=F*4;V=U*4
 f.radar_map_rect.argtypes=[U,U,c.c_int,P,P];f.radar_clear_rect.argtypes=[U,U,P,c.POINTER(U)];f.radar_delta.argtypes=[U,U,c.c_int,P,P];f.radar_camera_mode.argtypes=[U,U,U];f.radar_project.argtypes=[U,U,U]
 n=0
 def ck(cond):
  global n
  assert cond;n+=1
 def near(a,b):return all(abs(x-y)<.002 for x,y in zip(a,b))
 # Recorded mask boundaries from 5D62CA/E0/F6/630F at 3840x2160.
 r=A(3426,163.99997,124,124);out=A();v=V();dx=F();dy=F()
 ck(f.radar_map_rect(3840,2160,1,r,out));ck(near(out,[3174,168,372,372]));ck(f.radar_clear_rect(3840,2160,out,v));ck(list(v)==[3171,165,381,381])
 ck(f.radar_delta(3840,2160,1,c.byref(dx),c.byref(dy))==18)
 # Recorded outer frame; mask inset must grow from 2 to 6 physical px.
 frame=[3424,162,3552,290];q=[(x-(dx.value if i%2==0 else dy.value))*3 for i,x in enumerate(frame)]
 ck(near(q,[3168,162,3552,546]));ck(near([out[0]-q[0],out[1]-q[1],q[2]-out[0]-out[2],q[3]-out[1]-out[3]],[6]*4))
 ck(near([out[0]+out[2]/2,out[1]+out[3]/2],[3360,354]))
 ck(not f.radar_map_rect(3840,2160,1,out,A())) # no double scaling
 for w,h in [(1600,900),(1920,1080),(2560,1440),(3840,2160),(7680,4320)]:
  for safe in [0,1]:
   s=w/1280;dx=(w-1280)*(.925 if safe else 1);dy=(h-720)*(.075 if safe else 0)
   ck(f.radar_map_rect(w,h,safe,A(1058+dx,56+dy,124,124),out));ck(near(out,[1058*s,56*s,124*s,124*s]));ck(f.radar_clear_rect(w,h,out,v));ck(list(v)==[int(x*s+.5) for x in [1057,55,127,127]])
  for mode in range(23,29):ck(f.radar_camera_mode(mode,w,h)==28)
 for w,h in [(1280,720),(640,480),(1280,1600),(0,0),(32768,18432)]:
  ck(not f.radar_map_rect(w,h,1,r,out));ck(f.radar_camera_mode(23,w,h)==23)
 for vals in [(0,0,124,124),(3426,164,372,372),(3426,164,124,50),(math.nan,164,124,124),(3426,math.inf,124,124)]:ck(not f.radar_map_rect(3840,2160,1,A(*vals),out))
 for update in [0x59e1fe,0x59da58]:ck(f.radar_project(0x493707,update,0x10000004));ck(not f.radar_project(0x493707,update,0x18))
 ck(not f.radar_project(0x493707,0x59e1ff,0x10000004));ck(f.radar_camera_mode(22,3840,2160)==22)
 f.radar_large_rect.argtypes=[U,U,c.c_int,P,P];f.radar_large_clear.argtypes=[U,U,P,c.POINTER(U)]
 for w,h in [(1600,900),(1920,1080),(2560,1440),(3840,2160),(7680,4320)]:
  s=h/720;dx=(w-1280)*.075;dy=(h-720)*.075
  ck(f.radar_large_rect(w,h,1,A(dx+111,dy+107,514,176),out));ck(near(out,[111*s,107*s,514*s,176*s]));ck(f.radar_large_clear(w,h,out,v));ck(list(v)==[int(x*s+.5) for x in [112,108,513,175]])
  ck(not f.radar_large_rect(w,h,1,out,A()))
 for w,h in [(1600,900),(1920,1080),(2560,1440),(3840,2160),(7680,4320)]:
  for pct in range(50,101,5):
   f.set_scale(pct);s=w/1280;k=pct/100;dx=(w-1280)*.925;dy=(h-720)*.075
   ck(f.radar_map_rect(w,h,1,A(dx+1058,dy+56,124,124),out));ck(near(out,[w*.925+(1058*s-w*.925)*k,h*.075+(56*s-h*.075)*k,124*s*k,124*s*k]));ck(f.radar_clear_rect(w,h,out,v))
   dx=(w-1280)*.075;ck(f.radar_large_rect(w,h,1,A(dx+111,dy+107,514,176),out));ck(near(out,[w*.075+(111*s-w*.075)*k,h*.075+(107*s-h*.075)*k,514*s*k,176*s*k]));ck(f.radar_large_clear(w,h,out,v))
 # Rounded rasters: both axes must agree with the corresponding frame and clear extents.
 for w,h in [(1281,721),(1366,768),(1601,901),(3841,2161)]:
  for pct in range(50,101):
   f.set_scale(pct);sx=w/1280*pct/100;sy=h/720*pct/100
   dx=(w-1280)*.925;dy=(h-720)*.075
   ck(f.radar_map_rect(w,h,1,A(dx+1058,dy+56,124,124),out));ck(near(out,[w*.925+(1058-w*.925*1280/w)*sx,h*.075+(56-h*.075*720/h)*sy,124*sx,124*sy]));ck(f.radar_clear_rect(w,h,out,v));ck(list(v)==[int(out[0]-sx+.5),int(out[1]-sy+.5),int(out[2]+3*sx+.5),int(out[3]+3*sy+.5)])
   dx=(w-1280)*.075;ck(f.radar_large_rect(w,h,1,A(dx+111,dy+107,514,176),out));ck(near(out,[w*.075+(111-96)*sx,h*.075+(107-54)*sy,514*sx,176*sy]));ck(f.radar_large_clear(w,h,out,v));ck(list(v)==[int(out[0]+sx+.5),int(out[1]+sy+.5),int(out[2]-sx+.5),int(out[3]-sy+.5)])
 for w,h in [(1279,1200),(2560,719),(1920,2560),(7681,4320),(0xffffffff,0xffffffff)]:
  ck(not f.radar_map_rect(w,h,1,r,A()));ck(f.radar_camera_mode(23,w,h)==23)
 print(n,'radar geometry, camera-mode and scope checks PASS')
