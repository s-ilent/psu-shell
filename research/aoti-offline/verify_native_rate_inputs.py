"""Pinned native input timing and task constructor census (read-only)."""
import hashlib
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
SPANS = (
    (0x75ad40,0x105,"323d4d3b4475f94245fbb45eb69183f6e0892bf8d172ee9ffc5832b13d231f8d"),
    (0x75a700,0x2b,"afa475457bb6cf3b27624022517ba2e2e2b450dd4aa1c80f07ccfefc7b69ca59"),
    (0x75afb0,0x28,"6853e56d8b0d7179507e9b23d63a2080a9b0b8574eff659aef5dec8d72683c0e"),
    (0x75bb30,0xd4,"a7d4a8cc1ec6886fa57e1e841e24a9b17b34469d63e4332ca481778bcae8bbae"),
    (0x75b730,0x67,"9ec9dbf30b253976de5097266fe2ebc8d2fef0ecdd59124b6a5203c5b505d465"),
    (0x75b880,0x1c,"3ba48219e182a493c468e0e860de0341bea791952d8df24118059e8913340eee"),
    (0x850150,0x1a,"2a5e99bacbaddf833ed1c2e5f3030d7c3aa5b99430aacfd5454ab5db76ebc19d"),
    (0x761710,0x14e,"f2a9e979f5e3aa3aac05c19476378eaab1c3ac43a8b42cb1a2e86187d1e9f366"),
    (0x809580,0x2b,"445ca2b1754f03fd818527899955b086113dd6100322913f986f7c89d87411b9"),
    (0x762f00,0x13a,"163a2daf6a200604e3ccae5f923a9619e342d126e6768b6d74bef6f271a4bdc7"),
    (0x763390,0x46,"ab3d322020f2c9c370b0bc902ba826fbf9cd1a910d53bda4680bf24487d67a86"),
    (0x7633e0,0x66,"203719f811dd290f0d5940990df3fc8cc804397bf7d35fcdc163b1626dd38324"),
    (0x763450,0x3e,"afb834544b18497f112bdaf25ef9990fbec31bf46af6e2605d772e46594051e4"),
    (0x763210,0x31,"d00e0382270d12d3806d6a5e5a03e75601f889f0990f80021a767b3699dc329f"),
    (0x761e4c,0x1d,"435ff051813633418597c2b8c065311682f900c7911e13469c5acc987626308f"),
    (0x553df0,0x53,"8bfafaeb75b34f62fd11e13978d79b1d8e2da83715b2de29878e2f0c3d81dcb3"),
    (0x553fb0,0x71,"15066e60ccbe10d7ad58c1852a7f6ddc0d95bdc1374ab55147b4f4717706dcf8"),
    (0x554030,0x4d,"9dc5a2836ab65831e0eba484caca4ae568098de17990d0a69595333a353c045c"),
    (0x75a790,0x1a7,"a5ceab79d06ce3903c2a4ac53761a103f6b58aba0643f1444a2fc4f997349856"),
)
CALLS = ((0x75a913,0x75ad40),(0x75adfa,0x75b480),(0x75afca,0x75a700),
         (0x75ba45,0x75bb30),(0x75bb71,0x75b480),(0x7617ef,0x75b480),
         (0x76180f,0x809580),(0x762fd1,0x75b480),(0x762fe1,0x7633e0),
         (0x763024,0x763450),(0x763035,0x763390),(0x761e61,0x763210),
         (0x760cf6,0x75b5e0),(0x760d0a,0x762f00))
DIVS = (0x41b30c,0x41baee,0x41c17c,0x41c590,0x4205a4,0x437d5f,0x437ea8,
        0x45e070,0x469a97,0x477678,0x4a5d25,0x517f60,0x5278e5,0x55b30f,
        0x58e86b,0x5fc1fb,0x62a34b,0x62b094,0x62b217,0x6baff4,0x6bb074,
        0x6bb083,0x707b7a)

def verify(path):
    with ZipFile(path) as z:
        data = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest() == SHA
    def read(va,n):
        if 0x401000 <= va and va+n <= 0x850800:
            pos = va-0x401000+0x400
        elif 0x853000 <= va and va+n <= 0x92ee00:
            pos = va-0x853000+0x451c00
        else:
            raise ValueError(hex(va))
        return data[pos:pos+n]
    for va,n,h in SPANS:
        assert hashlib.sha256(read(va,n)).hexdigest() == h,hex(va)
    for site,target in CALLS:
        op,rel = struct.unpack('<Bi',read(site,5))
        assert op == 0xe8 and site+5+rel == target,hex(site)
    assert struct.unpack('<III',read(0x859bc0,12)) == (0xffffffff,15,21)
    assert read(0x86e600,44).startswith(b'E1122629 mwPlySetFrmSync: handle is invalid.')
    with tempfile.TemporaryDirectory() as d:
        exe = Path(d)/'off.exe'
        exe.write_bytes(data)
        asm = subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(exe)],text=True)
    rows = [(int(m[1],16),m[2]) for line in asm.splitlines()
            if (m:=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',line))]
    assert tuple(va for va,s in rows if s=='idiv   DWORD PTR ds:0x9a3830') == DIVS
    ctor = [i for i,(_,s) in enumerate(rows) if re.fullmatch(r'call\s+0x553df0',s)]
    assert len(ctor) == 258
    # Candidate only: nearby immediate stores to object offset zero, backed by
    # a three-entry executable-address table. Not a resolved class hierarchy.
    print('constructor_call\tstore\tvtable_candidate\tdelete_candidate\tupdate4_candidate\tupdate8_candidate')
    matched = 0
    tables = set()
    for i in ctor:
        found = None
        for va,s in rows[i+1:i+33]:
            if s.startswith(('ret','int3','jmp')): break
            m = re.fullmatch(r'mov\s+DWORD PTR \[(?:eax|ebx|esi|edi|ebp)(?:\+0x0)?\],0x([0-9a-f]+)',s)
            if not m: continue
            a = int(m[1],16)
            if a%4 or not 0x853000 <= a <= 0x92ee00-12: continue
            v = struct.unpack('<III',read(a,12))
            if not all(0x401000 <= p < 0x850800 for p in v): continue
            found = (va,a,*v)
            break
        if found:
            matched += 1
            tables.add(found[1])
            print('\t'.join(f'0x{v:08X}' for v in (rows[i][0],*found)))
        else:
            print(f'0x{rows[i][0]:08X}\tUNRESOLVED')
    print(f'{len(SPANS)} spans, {len(CALLS)} calls, {len(DIVS)} integer divisions; {len(ctor)} task constructor sites, {matched} nearby table candidates, {len(tables)} distinct candidates PASS',file=sys.stderr)

if __name__ == '__main__':
    verify(sys.argv[1])
