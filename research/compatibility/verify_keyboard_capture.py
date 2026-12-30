"""Pin original keyboard-capture filtering and PSUC alternate page trigger."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

OPTION = '''40a7e8 66 64ed5b0d84e05386e5fce768925c592ed5692f865dcc598877bec7bc5c940f7f
40a82c 136 0d3799c290fa78a73081e00d8225996c0f1d277df88f00744bce1bb9d793d1d2
4073d0 112 e4bb04b2c9a7702f30fe0cfeb2c17d844b5f2994626b4f64cf3b1c5ba85a4c8f
40b188 78 644e524538587dba415037164b64a9ccb27898e88556696c38107065aa22b3fb
40b1d8 31 8f6b358044a0d253c61c9479c01b409e5f05e9140ae3a6fc44427b8e8255a505
40a150 68 d4648f9fdf7ebd14362f985fc2dc10eccfe1377f032b4b5cac0fa6adf795f671
40ad18 56 6ab74e9e429b6935fe9cc7b013e171618371ba7273977c92b91daa3d20af3107
40ae0e 9 b58244b136d39b1bdf3c4c20beecd603d26b14aee2cee79b4bf78bb55a778063
49e610 1028 8070f672957f0198781cca0a7dd0f5c776291f8aaa980144612e6b68e2d5dc01'''
PSUC = '''586f43 63 3c7c7d0ba8afde79a8840116dc87f09b000cfcf801c00585e5e4ebb067f191e0
587251 63 f4381273e1e2725cfa6c63e571af3c5b211b94621d8a221accaedafce1a58e6c
58e25b 60 39d3eca4b941a725a66b21bbc3ad9741f5d4d4fee8a81855d813550e6e072175
58e568 61 9384dfa683115373b95f905c256b3f50938a54a3634b2066ff795d849e604263
773770 35 24c0097ed75042775240754c04f0a98a660f1549e72e8ed1cad7ab58ed4256ca'''


def verify(data, sha, spans):
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I', data, 60)[0]
    base = struct.unpack_from('<I', data, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<4I', data, first+40*i+8) for i in range(struct.unpack_from('<H', data, pe+6)[0])]
    _, rva, size, raw = sections[0]
    code, start = data[raw:raw+size], base+rva
    def read(a, n):
        for _, v, length, off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos = off+a-base-v
                return data[pos:pos+n]
        raise ValueError(hex(a))
    def literals(a):
        return [start+m.start() for m in re.finditer(re.escape(struct.pack('<I',a)),code)]
    def edge(a, target):
        op, rel = struct.unpack('<Bi',read(a,5))
        assert op == 0xe8 and a+5+rel == target
    for line in spans.splitlines():
        a, n, h = line.split()
        assert hashlib.sha256(read(int(a,16),int(n))).hexdigest() == h
    return read, literals, edge


def main(archive, psuc):
    with ZipFile(archive) as z:
        data = z.read('option.exe')
    read, lit, edge = verify(data,'092c0c9d85681ac740534b83f1b67ebdcfa0230aed32a796c53603e1ec62de9f', OPTION)
    table = struct.unpack('<256I',read(0x49e610,1024))
    assert struct.unpack('<I',read(0x49ea10,4))[0] == 256
    assert struct.unpack('<11I',read(0x40a848,44)) == (0x40a8b0,0x40a8b2,0x40a8b2,0x40a8b2,0x40a8b2,0x40a8b0,0x40a8b2,0x40a8b2,0x40a8a4,0x40a8ac,0x40a8a8)
    # Model the pinned sanitizer's zero-return branches for unsigned byte VKs.
    blocked = {8,13,16,17,18,19,20,21,25,27,28,29,44,91,92,93,144,145}
    assert sum(bool(v) for v in table) == 109
    effective = [table[0 if i in blocked else i] for i in range(256)]
    assert table[0] == 0 and table[13] == 56 and effective[13] == 0
    assert sum(bool(v) for v in effective) == 96
    assert len(set(effective)-{0}) == 96
    assert lit(0x49ede0) == [0x40a8f1,0x40a91b,0x40ad21]
    assert read(0x40ace0,27) == bytes.fromhex('33d2b8dced4900eb098b088948fc4283c02c3b1500f349007cefc3')
    for a,t in ((0x4073f9,0x40a7e8),(0x40b1a8,0x40a7e8),(0x40a7ef,0x40a82c),(0x40a180,0x40ace0),(0x40a56f,0x40ad18)):
        edge(a,t)
    read,lit,edge = verify(Path(psuc).read_bytes(),'e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',PSUC)
    assert read(0x9922b4,1) == b'\0'
    assert lit(0x9922b4) == [0x586f4d,0x58725b,0x58e262,0x58e570]
    for a in (0x586f5a,0x587268,0x58e26f,0x58e57d): edge(a,0x773770)
    for a in (0x586f72,0x587280,0x58e287,0x58e595): edge(a,0x4bea20)
    print('PASS: 14 pinned spans, 13 call edges, 256 VK entries, 96 distinct nonzero mapped byte VKs after modeled filter, 4 alternate-page-slot operands')


if __name__ == '__main__':
    main(sys.argv[1],sys.argv[2])
