"""Read-only AOTI offline replay traversal receipts; does not run game code."""
import hashlib
import struct
import sys
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
SPANS = (
    ('draw_a', 0x4f3400, 553, 'ec0ed9ce0d89965540f3cff255a3a5f63633b6ce6247830e9113729cd830dd82'),
    ('draw_b', 0x4f3630, 213, '50dca69961d49e7399cd921bc28e8f5f1da1ad0bce6b353bffca52228524d0ae'),
    ('dispatcher', 0x553cb0, 94, '0c583d9da72ee304e236b19224c1cfb433eab644475e1920970b0c3dee1fa11c'),
    ('shadow_setup', 0x5d08b0, 380, '69eb249b877c0a7194bb6ff9de10752b975db6aa4dc919258b290e16c810e154'),
    ('shadow_finish', 0x5d0a30, 1560, '0ee30a47febe1bfde95e41e91f02e290d2b446047fc95edee634714f48d0a51d'),
    ('scene_targets', 0x49b440, 133, '4602c528663c7abd312581a4a5755dfa27f0a723029f83828b62754c01109c45'),
)
GROUPS_A = (2,4,5,8,9,10,11,12,13,14,15,17,18,24,25,23,19,20,21,22,26,27,28,29,30,31,32,33,35,36,37,38,39,40,41)
GROUPS_B = tuple(range(43,64))
CALLS = ((0x4f342a,0x5d08b0),(0x4f3439,0x5d0a30),(0x5d08d2,0x5d0630),
         (0x5d0921,0x5d0740),(0x5d102b,0x489320),(0x5d1035,0x5540c0),(0x5d103a,0x5d24f0))
# Exact indirect-call encodings; D3D9 vtable byte offsets, not fixed code targets.
COM = ((0x5d0952,'ff91a0000000'),(0x5d0969,'ff929c000000'),(0x5d0988,'ff9198000000'),
       (0x5d09a2,'ff9094000000'),(0x5d09de,'ff92bc000000'),(0x5d09f8,'ff92ac000000'),
       (0x5d0f66,'ff914c010000'),(0x5d0fae,'ff91bc000000'),(0x5d0fc5,'ff9094000000'),
       (0x5d0ffc,'ff929c000000'),(0x49b482,'ff9098000000'),(0x49b497,'ff9194000000'),
       (0x49b4b3,'ff90ac000000'))


def mapped(image):
    pe, = struct.unpack_from('<I',image,0x3c)
    assert image[pe:pe+4] == b'PE\0\0'
    machine,n = struct.unpack_from('<HH',image,pe+4)
    assert machine == 0x14c
    opt, = struct.unpack_from('<H',image,pe+20)
    assert struct.unpack_from('<H',image,pe+24)[0] == 0x10b
    base, = struct.unpack_from('<I',image,pe+52)
    assert base == 0x400000
    sections = []
    for i in range(n):
        va,size,raw = struct.unpack_from('<III',image,pe+24+opt+i*40+12)
        sections.append((base+va,size,raw))
    def read(va,n):
        for start,size,raw in sections:
            if start <= va and va+n <= start+size:
                result = image[raw+va-start:raw+va-start+n]
                assert len(result) == n
                return result
        raise ValueError(hex(va))
    return read


def verify(path):
    with ZipFile(path) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == SHA
    read = mapped(image)
    for name,va,n,digest in SPANS:
        assert hashlib.sha256(read(va,n)).hexdigest() == digest,name
    rows = []
    for (_,va,n,_),expected in zip(SPANS[:2],(GROUPS_A,GROUPS_B)):
        body = read(va,n)
        found = []
        for i in range(n-9):
            if body[i] == 0xbf and body[i+5] == 0xe8 and va+i+10+struct.unpack_from('<i',body,i+6)[0] == 0x553cb0:
                group, = struct.unpack_from('<I',body,i+1)
                found.append(group)
                rows.append((va+i+5,group))
        assert tuple(found) == expected
    for site,target in CALLS:
        op,rel = struct.unpack('<Bi',read(site,5))
        assert op == 0xe8 and site+5+rel == target,hex(site)
    for site,encoding in COM:
        assert read(site,6) == bytes.fromhex(encoding),hex(site)
    assert read(0x5d09b4,5) == bytes.fromhex('b800040000')  # 1024-square viewport
    assert read(0x5d09eb,12) == bytes.fromhex('6a006a006aff6a036a006a00')  # clear flags 3
    assert read(0x553cb0,5) == bytes.fromhex('83ff407d4e')
    assert read(0x553cea,6) == bytes.fromhex('ff561083c404')
    print('site\tbucket')
    for site,group in rows:
        print(f'0x{site:08X}\t{group}')
    print(f'{len(SPANS)} body hashes, {len(rows)} ordered group calls, {len(CALLS)} direct calls, {len(COM)} COM call receipts PASS',file=sys.stderr)


if __name__ == '__main__':
    verify(sys.argv[1])
