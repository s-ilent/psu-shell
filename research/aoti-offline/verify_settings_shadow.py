"""Read-only native shadow resource, category owner and hidden AA receipts."""
import hashlib
import struct
import sys
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
SPANS = '''005d01e0 428 ee4e0925d3b90d4d79c7045d5820c1a09b191a1f8dec0e2145fe3e4355c24212
005d0390 96 51eaac61bc7b4d06ac89496b7db2612c429b7c686cefd22fc1be4292bca136ea
005d0420 75 8d3e9053a8631188de46df91cd9c3042eecf342062ca076459854e6b9937e9b8
005d0470 178 0a8256e2d6fb4e6eb3dcb95991bca1c7f7920006c6422e5b18ff48f9d781316f
005d0560 103 cb54d065b8cf8bf7bd0dbb6323f84d470917c7704cc9f1a26b62e9933d1faa14
005d08b0 380 69eb249b877c0a7194bb6ff9de10752b975db6aa4dc919258b290e16c810e154
005d0faa 158 1f8bc4bee01c9042f2a7d6024c5e50b99a7be11592ae43422af20a8e25640240
004f3400 62 8d1348298c4cdc61cb946a167c730caa6c71f8aa70517b4dd5540a7d65dfc08c
00512bd0 98 f24820a7556cd7c05c90417bec2dd138308470dcada4329eb662a482e60d83e5
00620a60 35 119ce8da6933a89ade6dfaa0393593f1f117aff1968ac0f2a0960af6f7a71e85
00623040 197 5fbc1baa2cb766f050dd79800f75a382d4626e470149f5f4591723c861c65d2f
0051c3f0 90 73eb009e03dbf22a0815ee3411e3acffda0856b4bdfcafad19422fd58a6de897
00504c30 55 b606fbc0fbddb34642374c1558d1c55f53a9c5c83904eda7658c80d12b32330b
00502b90 100 0ee32b12fdabca28a91048ab64a8b61e8b362338af4897e703f8f11131950ce5
00502950 32 6b512fe45389785beb1fc6f26dcd4ebfff6034682c155a787443f66286d58a18
005cb716 29 dd9ee229235f84e9696de586ff8c868b7118dac4da67ab6a71ae7b1a3dcc12b0
0075f403 20 efa539fe04f8c88d6a05412e71e5e37b4e9528ce07035236a643e0c8e23b0c51'''
CALLS = [(0x477021,0x5d01e0),(0x47725e,0x5d0390),(0x5d044a,0x5d0470),
         (0x5d04e0,0x758530),(0x4f342a,0x5d08b0),(0x4f3434,0x553cb0),
         (0x4f3439,0x5d0a30),(0x512bf2,0x5d05d0),(0x620a6d,0x623040),
         (0x623048,0x5d05d0),(0x51c3f0,0x5d05d0),(0x51c40d,0x504c30),
         (0x502bc0,0x502950),(0x51b3b6,0x51c3f0),(0x51b436,0x51c3f0)]


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == SHA
    pe = struct.unpack_from('<I', image, 60)[0]
    opt = pe+24
    assert image[pe:pe+4] == b'PE\0\0'
    assert struct.unpack_from('<H', image, pe+4)[0] == 0x14c
    base = struct.unpack_from('<I', image, opt+28)[0]
    assert base == 0x400000
    count = struct.unpack_from('<H', image, pe+6)[0]
    start = opt+struct.unpack_from('<H', image, pe+20)[0]
    sections = [struct.unpack_from('<IIII', image, start+40*i+8) for i in range(count)]

    def read(va,n):
        for _, rva, raw_size, raw in sections:
            off = va-base-rva
            if 0 <= off <= raw_size-n:
                return image[raw+off:raw+off+n]
        raise ValueError(hex(va))

    def u32(a):
        return struct.unpack('<I',read(a,4))[0]

    def owner(v):
        col = u32(v-4)
        sig, off, cd, td, ch = struct.unpack('<5I',read(col,20))
        name = read(td+8,100).split(b'\0')[0]
        assert sig == off == cd == 0 and name.startswith(b'.?AV') and u32(ch) == 0
        return name.decode('ascii')[4:-2]

    for line in SPANS.splitlines():
        a,n,sha = line.split()
        assert hashlib.sha256(read(int(a,16),int(n))).hexdigest() == sha,a
    for a,t in CALLS:
        op,rel = struct.unpack('<Bi',read(a,5))
        assert op == 0xe8 and a+5+rel == t,hex(a)
    assert struct.unpack('<3I',read(0x8c2b18,12)) == (0x6f,0x72,0x15)
    for a,code in [(0x5d032c,'ff505c'),(0x5d0367,'ff5274'),(0x5d0382,'ff5148'),
                   (0x5d0952,'ff91a0000000'),(0x5d0969,'ff929c000000'),
                   (0x5d0988,'ff9198000000'),(0x5d09a2,'ff9094000000'),
                   (0x5d09de,'ff92bc000000'),(0x5d09f8,'ff92ac000000'),
                   (0x5d0fc5,'ff9094000000'),(0x5d0ffc,'ff929c000000')]:
        expected = bytes.fromhex(code)
        assert read(a,len(expected)) == expected,hex(a)
    assert owner(0x8c2aec) == 'TShadowMap' and u32(0x8c2aec) == 0x5d0530
    assert owner(0x8b2a58) == 'TPartyClient'
    assert owner(0x8c8e3c) == 'TEnemyComponent' and u32(0x8c8e50) == 0x620a60
    for v,name in [(0x8b365c,'TPlayer'),(0x8b3bdc,'TPlayerPad'),
                   (0x8b3f94,'TPlayerSender'),(0x8c65d4,'TApc')]:
        assert owner(v) == name and (u32(v+16),u32(v+20)) == (0x51b3b0,0x51b430)
    # Bounded scan of the initialized data section for primary vtable slot 4.
    # RTTI validates the owner; this is not a list of active runtime casters.
    data = read(0x853000,0xdbe00)
    objects = []
    for i in range(16,len(data)-3,4):
        if struct.unpack_from('<I',data,i)[0] != 0x512bd0:
            continue
        v = 0x853000+i-16
        try:
            name = owner(v)
        except (ValueError,AssertionError,UnicodeDecodeError):
            continue
        objects.append((v,name))
    assert len(objects) == 49 and len(set(name for _,name in objects)) == 49
    assert {'TObjDoor','TObjBreak','TObjLODModelPlayer','TMyRoomSetter','TObjBase'} <= {name for _,name in objects}
    for v,name in objects:
        print(f'{v:08X}\t{name}\t512BD0')
    print('Shadow: 17 spans, 15 calls, 11 COM slots, format table, 49 object and 7 named owner receipts PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
