"""Compile x86 Windows object and check COM wrapper stdcall RET immediates."""
import re,subprocess,tempfile
from pathlib import Path
with tempfile.TemporaryDirectory() as d:
 obj=Path(d)/'trace.obj'
 subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/O2','/GS-','/TC','/Zl','/DEXPERIMENT=13','/DWORLD_LABELS=1','/DWORLD_REFINEMENT=1','/DWORLD_DIALOGUE=1','/DRADAR_REFINEMENT=1','trace.c',f'/Fo{obj}'],check=True)
 s=subprocess.check_output(['objdump','-d','-Mintel',str(obj)],text=True)
 for name,size in [('create',28),('begin',4),('end',4),('present',20),('reset',8),('release',4)]:
  m=re.search(r'(?m)^\w+ <_hook_render_'+name+r'@\d+>:\n(.*?)(?=\n\s*\n|\Z)',s,re.S);assert m,name
  lines=[l.strip() for l in m[1].splitlines() if re.search(r'\bret\s+0x',l)]
  assert lines and all(int(re.search(r'ret\s+0x([0-9a-f]+)',l)[1],16)==size for l in lines),(name,lines)
  print(f'{name}: stdcall stack cleanup {size} bytes ({len(lines)} return paths) PASS')
