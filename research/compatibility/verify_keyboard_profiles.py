"""Compare keyboard configuration and native context layout, without execution."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

# File hash, action table, token table, context table/count, reader/caller, initializer.
PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', 0x96add8, 0x8870f8, 0x96ad60, 114, 0x4bbd60, 0x4bb1cb, 0x4bb480),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', 0x95a270, 0x86fbf0, 0x95a1f8, 114, 0x4bbbc0, 0x4bb02b, 0x4bb2e0),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda', 0x9922d0, 0x89dc08, 0x992258, 117, 0x4bf170, 0x4be47b, 0x4be770),
    ('092c0c9d85681ac740534b83f1b67ebdcfa0230aed32a796c53603e1ec62de9f', 0x49edd8, 0x49ea14, 0, 0, 0, 0, 0),
)
ROW_HASHES = ('73759c9b9b3b29782b30c7f46d0dceddc822f811804ab69bdbd067b3d7c1850b',)*2 + (
    '6294b2baeddcd44fdbbd04a19a8f742b8d6e23fb86f6c1a98a9e542b81e3d50d',
    '192ee1189ef96fe6820322ec1d5b8f2712fb8408fb94887738cdd39dd4f84014',
)
CONTEXT_HASHES = ('f13b113fc190c694e866f6b114cf3685b7474455f0712178a85ae6067a380a86', '1c1e9169c7c18487e42299777c30b811f60a29955166732e1d356fd71ab7e2ab', '770e8a506707383001ee3a0047b79602c3f2200d5378308bcffe15cd28d58a98')
CODE_HASHES = (
    ('1ffad9f06ccd8d8df37ae6c8b25f838e26788f1d3ef3a8d959d5a675923bbb75', '0739ef962cc27e894e77820e78ba308066e1dadb53292641e8140631cff14fff', '1af93d7f9c9e7afdc10ac151fd3b58c0acbe609044a35d3110f7624700a70a0e'),
    ('1760a2c1436a7e99dd738fd2114f366970fbc56cb4132ea49cb1d680fac491fb', 'b6880d920c3dddc895b56b2103457c8f15a86b371c563f12bda0245a1b8d69b1', 'f994ad67c806be33af86e56ba8ba8743e77a7daba5bb22d39d66aa689be5bd43'),
    ('c690f274bd9ae2087b8599168a6132b0b3be89e2e869bade7e25aee70f053210', '4c806521e5e51986cdd9e38cf3dac0e275547282653845543325ad31f4390ae5', '22fde81b978bed6390b0e0cc2ece23562318409a2f45deff4a144de5b72f74fc'),
)
OPTION_SPANS = '''40ab08 196 c7a5169188c17f7d348459647ed7bf812af87720113875c571e61ea8daa5ba7d
40abcc 248 ea56e04170e54672e67a81852021b43cd16475cf8dde02b6dd1b33763646da36
40acc4 27 f39da50698703062ab8cc1a0346029e8efc7d887a9f9343cf90104791d85788d
40ace0 27 fa4a226e190cc2f9aa611f64808b6d26d510a30ab698be04ef8ea9b186d01ddb
40acfc 27 c71fe382fc9f076c0ddb53329bef283915c48a0596f55312b9606c0810598c72
40ad18 56 6ab74e9e429b6935fe9cc7b013e171618371ba7273977c92b91daa3d20af3107
40ae34 33 630e6ce7841ed39ff6e5f4fd1bacf603e75616be03423e4babb5cdf97adebfd6
40ae58 14 76f8b11d56891c9c24e1598edfbf421309c49f9bd30d83e0d71c27224bac2c90'''


def digest(b):
    return hashlib.sha256(b).hexdigest()


def verify(data, index):
    sha, table, tokens, context, count, reader, caller, init = PROFILES[index]
    assert digest(data) == sha
    pe = struct.unpack_from('<I', data, 60)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I', data, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<4I', data, first+40*i+8) for i in range(struct.unpack_from('<H', data, pe+6)[0])]
    _, rva, size, raw = sections[0]
    start, code = base+rva, data[raw:raw+size]

    def read(a, n):
        for _, v, length, off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos = off+a-base-v
                return data[pos:pos+n]
        raise ValueError(hex(a))

    def u32(a):
        return struct.unpack('<I', read(a, 4))[0]

    def text(a):
        return read(a, 32).split(b'\0')[0].decode('ascii')

    def literals(a):
        return [start+m.start() for m in re.finditer(re.escape(struct.pack('<I', a)), code)]

    pairs = [(i, text(p)) for i,p in struct.iter_unpack('<II', read(tokens, 960))]
    assert [i for i,_ in pairs] == list(range(120))
    assert digest('\n'.join(f'{i}:{s}' for i,s in pairs).encode()) == 'f4973393fa27f5d4f9f620e1d6ac2f4753b83a5615809589e1c9a3cb61cb312a'
    rows = []
    stride, k, n = (40,3,31) if count else (44,4,30)
    for i in range(n):
        x = struct.unpack('<'+'i'*(stride//4), read(table+i*stride,stride))
        rows.append((text(x[k]), x[k-1], x[k+1:]))
    assert digest(repr(rows).encode()) == ROW_HASHES[index]
    if count:
        assert digest(read(context,count)) == CONTEXT_HASHES[index]
        for a,n,h in zip((reader,reader-0x70,init),(213,101,124),CODE_HASHES[index]):
            assert digest(read(a,n)) == h
        assert [start+i for i,x in enumerate(code[:-4]) if x == 0xe8 and start+i+5+struct.unpack_from('<i',code,i+1)[0] == reader] == [caller]
        assert read(init+0x6f,5) == b'\x05'+struct.pack('<I',0x1f8 if index==2 else 0x1ec)
        assert all(s < count for _,_,slots in rows for s in slots)
        assert rows[13] == ('PL_VEHICLE_ATK',0,(-1,)*6)
        if index == 2:
            assert read(context+90,3) == bytes((110,115,0))
            for slot, sites in ((90,[0x586e88,0x589d63,0x589e6e]),(91,[0x587198,0x589b43,0x589c4e]),(92,[0x586f4d,0x58725b,0x58e262,0x58e570])):
                assert literals(context+slot) == sites
                for a in sites:
                    assert read(a-2,2) == b'\x8a\x15'
            for vt,name,slots in ((0x8d2c0c,b'.?AVTWindowList@@',((85,0x586db0),(86,0x5870b0),(93,0x589a60),(94,0x589b90),(95,0x589c80),(96,0x589db0))), (0x8d38b4,b'.?AVTWindowSelectActivityLog@@',((85,0x58e110),(86,0x58e440)))):
                assert read(u32(u32(vt-4)+12)+8,len(name)+1) == name+b'\0'
                for slot,target in slots:
                    assert u32(vt+slot*4) == target
    else:
        for line in OPTION_SPANS.splitlines():
            a,n,h = line.split()
            assert digest(read(int(a,16),int(n))) == h
        assert u32(0x49f300) == 30 and u32(0x49edd4) == 120
    print(f'Profile {index}: {len(rows)} action records, 120 key tokens, {count} native context slots PASS')
    return [(key,default) for key,default,_ in rows]


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        off = z.read('PsuIlluminusOff.exe')
        on = z.read('PsuIlluminus.exe')
        assert on == z.read('PsuIlluminus_Clementine.exe')
        option = z.read('option.exe')
    a,b,c,d = [verify(data,i) for i,data in enumerate((off,on,Path(sys.argv[2]).read_bytes(),option))]
    assert a == b == c and d == [r for r in a if r[0] != 'PL_VEHICLE_ATK']
    print('All shared defaults match; vehicle attack has no contextual destinations.')
