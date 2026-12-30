"""Read-only timing cross-reference census for the pinned AOTI offline PE.
Requires GNU objdump; outputs TSV to stdout, summary to stderr. No game execution.
Usage: python verify_native_rates.py 'PHANTASY STAR UNIVERSE Illuminus.zip' > timing-refs.tsv
"""
import hashlib
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
COUNTS = {0x9a3824:52, 0x9a382c:593, 0x9a3830:203, 0x9a3834:193,
          0x9a3838:51, 0x9a383c:30, 0x9a3840:3, 0x9a3844:83,
          0xa6c610:4, 0xa6c618:3}
SETTER = (0x46d99c,0x47201c,0x472213,0x477503,0x4775b5,0x477c40,0x4b3f16,
          0x4b498d,0x5e5d94,0x5e5d9f,0x5e5daa,0x5e5db5,0x5e5deb,0x5ebf5e,
          0x5ec12e,0x5ec4ba,0x5ece6b,0x5ed09d,0x5ed3f3,0x5f1580,0x5f15df,
          0x5fe97b,0x5feacc,0x64e3b3,0x64ee48,0x6ab5ed,0x6ab6db)
GETTER = (0x75adfa,0x75bb71,0x75e9c6,0x75eabf,0x75eb04,0x7617ef,0x762fd1)
SPANS = (
    (0x46e630,74,'68b7216e705c74106da3c6c3a441e122a6bd2c1b9084a649a1f512430001a730'),
    (0x46d910,56,'160cbff240ce8d2d04d175fb99b84a8f427b8d9768e22d1b7522f9d245a1c1b0'),
    (0x5ed72d,115,'bcf736fe32fad3257ec0cbfcba7b4b72fbbf35a399a9c9011cfa260950d0917a'),
    (0x75b460,20,'24791a0b09385057aa412c0c8e2b3108aff43eb6293d4badd22e6acece06dd91'),
    (0x757670,20,'000e1cc782bfb485ac4272a5d106740ea5931052fe37687516d3c05a415d9514'),
    (0x75b4c0,23,'904dcd33575f4b51e4a6aaf7f2c1c9cb187a27a995ebd013c671b1fd466da548'),
    (0x75e920,130,'676559f23d1a4213c4d4283e8e98a2c39c44fa70c7fa43d7892e40632a988fcc'),
    (0x75e9b0,450,'0f3b0254676a8c327b74c7ee5da7bcf766c00d64839da6bc80e86bad3762be02'),
    (0x477628,44,'1b2bd8325f5cb97a257481c074e7d5bc89db45016b2c67ea2303ec640a0a8ad0'),
    (0x493660,127,'2c0b10f5aa592b9707c003ca3a06afe4ba505b47a2275249f4d7475189c538d6'),
    (0x4f8930,80,'255c14ae7ec689d2bc61875aa751def3d6e9615097d2b7a22b3661a3c3bee15d'),
    (0x4f8c20,107,'07e93035258620b4b21415bd579c9c5209c076a784c52cada3555ae4358e3cfa'),
    (0x4fee8f,47,'63c83b315b6782cb62085a8a687f7898695628901bb49f350138fc9152ae7eb1'),
    (0x6cf6b0,80,'2b6a8a089179da06e8462c6fc2c95e0096ef1a2872a40a129e817e1523e394d8'),
    (0x5278df,28,'d49f04f003825d5b39d12daef58ee3f229a961c0be9ba2cc2d7b9449dcf63591'),
    (0x75adfa,19,'446772eea28782693b1eabdd505a12b44162ad95c5a8e12a12ce34cc66215315'),
    (0x75bb71,74,'19a65cce6edbec0f0bf6edcfad29ff281b1313fac93d5a481dc196d55a2774b0'),
    (0x762fd1,34,'f20812e9e561d96085cb6e9bede92d9fad0be5b9e8c12e2f931f96c62cdcf26e'),
    (0x4699b0,113,'15bb3430041bdbf2aedb28c10f031dd285331f9c816b15c1d7306a68b0d5f9c8'),
    (0x553fb0,112,'96ffbeefe37a4fed3cd01b3b0bdd47cf5266c1a4709d707402d560d147a3cd44'),
    (0x554030,77,'9dc5a2836ab65831e0eba484caca4ae568098de17990d0a69595333a353c045c'),
)

def verify(path):
    with ZipFile(path) as z:
        data = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest() == SHA
    # Pinned PE section mappings; digest above is the exact identity gate.
    text = data[0x400:0x44fc00]
    base = 0x401000
    for va,n,digest in SPANS:
        assert hashlib.sha256(text[va-base:va-base+n]).hexdigest() == digest,hex(va)
    for va,value in ((0x909994,1.),(0x9099e8,60.),(0x909b14,30.)):
        assert struct.unpack_from('<f',data,va-0x853000+0x451c00)[0] == value
    for target,sites in ((0x46e630,SETTER),(0x75b480,GETTER)):
        for va in sites:
            op,rel = struct.unpack_from('<Bi',text,va-base)
            assert op == 0xe8 and va+5+rel == target
    with tempfile.TemporaryDirectory() as d:
        exe = Path(d)/'off.exe'
        exe.write_bytes(data)
        asm = subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(exe)],text=True)
    rows = {a:[] for a in COUNTS}
    calls = {0x46e630:[],0x75b480:[]}
    for line in asm.splitlines():
        m = re.match(r'^\s*([0-9a-f]+):\s+(.+)$',line)
        if not m: continue
        va,inst = int(m[1],16),m[2]
        for a in set(int(x,16) for x in re.findall(r'\b0x[0-9a-f]+\b',inst)) & COUNTS.keys():
            rows[a].append((va,inst))
        for target in calls:
            if re.fullmatch(r'call\s+0x%x'%target,inst): calls[target].append(va)
    assert tuple(calls[0x46e630]) == SETTER
    assert tuple(calls[0x75b480]) == GETTER
    print('global\tinstruction_va\tinstruction')
    for a,n in COUNTS.items():
        raw = text.count(struct.pack('<I',a))
        assert raw == n == len(rows[a]),(hex(a),raw,len(rows[a]))
        for va,inst in rows[a]: print(f'0x{a:08X}\t0x{va:08X}\t{inst}')
    print(f'{sum(COUNTS.values())} direct address occurrences, {len(SETTER)} setter calls, {len(GETTER)} getter calls, {len(SPANS)} byte-span hashes, 3 constants PASS',file=sys.stderr)

if __name__ == '__main__':
    verify(sys.argv[1])
