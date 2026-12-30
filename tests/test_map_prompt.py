"""Exercise the existing deferred-font provenance and large-map classification.
Native signature checks optionally use the offline reference executable, not Wine."""
import _repo  # Shared tool import paths
import argparse, ctypes as c, re, struct, subprocess, tempfile
from pathlib import Path
from source_view import source
from source_slice import declaration_range

p = argparse.ArgumentParser()
p.add_argument('--exe', type=Path)
a = p.parse_args()
s = source()
part = declaration_range(s, 'static const u32 wrapper_returns', 'typedef struct {u32 ptr')
pred = declaration_range(s, 'static int large_map_font', 'static float combat_number_factor')
returns = [int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', part.split('};', 1)[0])]
map_parents = {0x5d36a8, 0x5d3749, 0x5d37eb}
dialogue_parents = {0x584e35, 0x584f5c, 0x587b48}
subtitle_parents = {0x557209}
with tempfile.TemporaryDirectory() as d:
    d = Path(d)
    (d/'test.c').write_text('typedef unsigned int u32;\n#define COUNT(a) (sizeof(a)/sizeof((a)[0]))\n'+part+pred+'\nu32 recover(const u32 *s,u32 off,u32 o){return nested_wrapper_parent(s,off,o);}\nint classify(u32 o,u32 p){return large_map_font(o,p);}\n')
    subprocess.run(['cc','-shared','-fPIC','-O2',str(d/'test.c'),'-o',str(d/'test.so')],check=True)
    f=c.CDLL(str(d/'test.so')); U=c.c_uint32
    f.recover.argtypes=[c.POINTER(U),U,U]; f.recover.restype=U
    f.classify.argtypes=[U,U]; f.classify.restype=c.c_int
    n=0
    for outer in returns + [0, 0x5d36a7, 0x5d374a, 0x5d37ec]:
        for origin in (0x4b8468,0x5672ef,0x4b8467):
            for parent in (0x5672ef,0x5672ee,0):
                stack=(U*256)(); off=0x13c
                stack[(off+0x140)//4]=parent
                stack[(off+0x140+0x9c)//4]=outer
                got=f.recover(stack,off,origin)
                expected=outer if origin==0x4b8468 and parent==0x5672ef and outer in map_parents|dialogue_parents|subtitle_parents else 0
                assert got==expected, (hex(origin),hex(parent),hex(outer),hex(got))
                assert f.classify(origin,got)==(got in map_parents and origin==0x4b8468)
                assert f.recover(stack,0,origin)==0
                n+=3
            assert f.classify(origin,outer)==(origin in (0x5672ef,0x4b8468) and outer in map_parents)
            n+=1
    print(n, 'map prompt provenance/classification checks PASS')
if a.exe:
    b=a.exe.read_bytes(); pe=struct.unpack_from('<I',b,0x3c)[0]
    assert b[pe:pe+4]==b'PE\0\0'
    nsec=struct.unpack_from('<H',b,pe+6)[0]; opt=struct.unpack_from('<H',b,pe+20)[0]
    base=struct.unpack_from('<I',b,pe+24+28)[0]; assert base==0x400000
    sections=[struct.unpack_from('<IIII',b,pe+24+opt+40*i+8) for i in range(nsec)]
    def at(va,n):
        for _,rva,size,raw in sections:
            delta=va-base-rva
            if 0<=delta and delta+n<=size: return b[raw+delta:raw+delta+n]
        raise AssertionError(hex(va))
    calls={0x4b8463:0x4b8090,0x5672ea:0x4b8090,0x4b874e:0x4b6f10,**{x-5:0x5672a0 for x in map_parents|dialogue_parents|subtitle_parents}}
    for site,target in calls.items():
        op,disp=struct.unpack('<Bi',at(site,5)); assert op==0xe8 and site+5+disp==target, hex(site)
    assert at(0x4b8090,6)==bytes.fromhex('81 ec e4 00 00 00')
    print(len(calls)+1, 'native signatures PASS')
