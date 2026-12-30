"""Normalize x86 stdcall import names produced by our freestanding cross-link.
Not needed with the Windows SDK import library used by build.cmd.
"""
from pathlib import Path
import re, struct, sys
for f in map(Path,sys.argv[1:]):
    b=bytearray(f.read_bytes()); pe=struct.unpack_from('<I',b,0x3c)[0]; opt=pe+24
    n=struct.unpack_from('<H',b,pe+6)[0]; st=opt+struct.unpack_from('<H',b,pe+20)[0]
    sections=[struct.unpack_from('<8s4I',b,st+i*40) for i in range(n)]
    def off(rva):
        for _,vs,va,rs,raw in sections:
            if va<=rva<va+rs:return raw+rva-va
        raise ValueError(hex(rva))
    def string(p):return bytes(b[p:b.index(0,p)])
    imp=off(struct.unpack_from('<I',b,opt+104)[0]); count=0
    while True:
        lookup,_,_,dll,iat=struct.unpack_from('<5I',b,imp)
        if not dll:break
        assert string(off(dll)).lower()==b'kernel32.dll'
        t=off(lookup or iat)
        while (v:=struct.unpack_from('<I',b,t)[0]):
            assert v<0x80000000
            p=off(v)+2; name=string(p); m=re.fullmatch(rb'_([A-Za-z0-9]+)@\d+',name)
            if m: b[p:p+len(name)]=m[1].ljust(len(name),b'\0');count+=1
            t+=4
        imp+=20
    f.write_bytes(b);print(f,count,'imports normalized')
