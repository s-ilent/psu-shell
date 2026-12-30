import _repo  # Shared tool import paths
from source_view import source
from pathlib import Path
import subprocess,tempfile,ctypes as c
s=source()
part=s[s.index('static int selectable_window'):s.index('static u32 selectable_seen')].replace('static int ','int ')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text('typedef unsigned int u32;\n'+part)
 subprocess.run(['cc','-shared','-fPIC',str(p/'t.c'),'-o',str(p/'t.so')],check=True)
 lib=c.CDLL(str(p/'t.so'));U=c.c_uint32;n=0
 lib.selectable_window.argtypes=[U,U,U];lib.selectable_stack_owner.argtypes=[c.POINTER(U),U,U,c.POINTER(U)]
 for vt in (0x8b769c,0x8b7f5c,0x8b85f4,0x8b8784,0x8bbd0c,0x8bbec4,0):
  for a in range(5):
   for flags in (0,0x20,0x80):
    assert bool(lib.selectable_window(vt,a,flags))==bool(vt and a==1 and not flags&0x20);n+=1
 for off in (0x13c,0x1e8):
  for outer in (0x5764fc,0x57668f,0x576690):
   for parent in (0x57de98,0):
    for owner in (0,0x12345678):
     a=(U*256)();i=(off+0x9c)//4;a[i+0xf0//4]=parent;a[i+2]=owner;out=U()
     assert bool(lib.selectable_stack_owner(a,off,outer,c.byref(out)))==bool(outer!=0x576690 and parent and owner);n+=1
 print(n,'selectable guard and synthetic stack checks PASS')
