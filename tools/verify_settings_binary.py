"""Verify x86 settings PE, executable entry and exact embedded schema."""
import hashlib
import struct
import sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
subsystem=3 if sys.argv[2:]==['--console'] else 2
assert sys.argv[2:] in ([],['--console'])
def u16(p):return struct.unpack_from('<H',b,p)[0]
def u32(p):return struct.unpack_from('<I',b,p)[0]
pe=u32(60);o=pe+24
assert b[:2]==b'MZ' and b[pe:pe+4]==b'PE\0\0'
assert u16(pe+4)==0x14c and not u16(pe+22)&0x2000 and u16(o)==0x10b and u16(o+68)==subsystem, 'unexpected machine or subsystem'
sections=[]
for i in range(u16(pe+6)):
    p=o+u16(pe+20)+40*i
    vs,va,rs,raw=struct.unpack_from('<IIII',b,p+8)
    sections.append((va,rs,raw,vs,u32(p+36)))
assert any(va<=u32(o+16)<va+vs and attr&0x20000000 for va,rs,raw,vs,attr in sections), 'nonexecutable entry'
def offset(rva,n=1):
    for va,rs,raw,vs,attr in sections:
        if va<=rva and rva+n<=va+rs:return raw+rva-va
    raise AssertionError('unmapped RVA')
base=offset(u32(o+96+2*8))
def resource_entry(d,id):
    p=base+d
    for i in range(u16(p+12)+u16(p+14)):
        name,target=struct.unpack_from('<II',b,p+16+8*i)
        if name==id:return target
    raise AssertionError(f'missing resource {id}')
t=resource_entry(0,10);assert t&0x80000000
n=resource_entry(t&0x7fffffff,101);assert n&0x80000000
p=base+(n&0x7fffffff);assert u16(p+12)==0 and u16(p+14)==1
entry=u32(p+20);assert not entry&0x80000000
rva,size=struct.unpack_from('<II',b,base+entry)
raw=offset(rva,size);expected=(Path(__file__).resolve().parents[1]/'settings/settings.tsv').read_bytes()
assert b[raw:raw+size]==expected
print(f'PE32 x86 {"console" if subsystem==3 else "GUI"}; executable entry; RCDATA 101: {size} exact schema bytes PASS')
print(f'{len(b)} bytes; SHA-256 {hashlib.sha256(b).hexdigest()}')
