# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[1] / 'tools'))
import json,struct,sys,tempfile,subprocess
from pathlib import Path
from inspect_build import PE
HOST_CHECK_DEF = r'''
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
'''
p=PE(sys.argv[1]); r=Path(__file__).resolve().parent; t=json.loads((r/'research/shader-manager-table.json').read_text());s=(r/'modules/graphics_shader_names.inc').read_text();assert len(t)==19
for i,e in enumerate(t):
 a=0x895d30+i*16;name,vs,ps,flags=struct.unpack('<4I',p.read(a,16));assert p.read(name,64).split(b'\0')[0].decode()==e['name'];assert e['record']==hex(a) and e['vs_member']==hex(8+i*20) and e['ps_member']==hex(12+i*20);assert e['vs_version']==hex(vs) and e['ps_version']==hex(ps) and e['flags']==hex(flags);assert '"'+e['name']+'"' in s
# guard key manager initialization and loader bounds in source image
assert p.read(0x6cbc2a,6)==bytes.fromhex('892db010d600')
assert p.read(0x6cbd5b,6)==bytes.fromhex('893db010d600')
assert p.read(0x6cc139,6)==bytes.fromhex('81fe30010000')
main='''int main(void){unsigned long m=0x100000;int i,p;for(p=0;p<2;p++){for(i=0;i<19;i++){unsigned long x=m+(p?12:8)+20*i;HOST_CHECK(gd_name_index(m,x,p)==i);HOST_CHECK(gd_name_index(m,x+1,p)==-1);HOST_CHECK(gd_name_index(m,x,!p)==-1);}HOST_CHECK(gd_name_index(m,m+(p?12:8)+380,p)==-1);HOST_CHECK(gd_name_index(m,m-1,p)==-1);HOST_CHECK(gd_name_index(0,8,p)==-1);}puts("120 shader name offset/negative tests PASS");}'''
with tempfile.TemporaryDirectory() as d:
 q=Path(d);(q/'t.c').write_text(HOST_CHECK_DEF+'#include <assert.h>\n#include <stdio.h>\n'+s+main);subprocess.run(['cc','-O2',str(q/'t.c'),'-o',str(q/'t')],check=True);subprocess.run([str(q/'t')],check=True)
print('19 native shader manager records, versions, member offsets and lifecycle anchors PASS')
