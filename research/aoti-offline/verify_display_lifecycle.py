"""Read-only receipts for the native AOTI offline presentation/reset boundary."""
import hashlib
import struct
import sys
from pathlib import Path


def verify(path):
    b = Path(path).read_bytes()
    assert hashlib.sha256(b).hexdigest() == '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
    pe = struct.unpack_from('<I', b, 0x3c)[0]
    opt = pe + 24
    assert struct.unpack_from('<H', b, pe + 4)[0] == 0x14c
    base = struct.unpack_from('<I', b, opt + 28)[0]
    assert base == 0x400000
    sec = opt + struct.unpack_from('<H', b, pe + 20)[0]
    sections = [struct.unpack_from('<8s4I', b, sec + 40*i) for i in range(struct.unpack_from('<H', b, pe+6)[0])]
    def read(va, n):
        rva = va - base
        for _, _, v, size, raw in sections:
            if v <= rva and rva+n <= v+size:
                return b[raw+rva-v:raw+rva-v+n]
        raise AssertionError(hex(va))
    receipts = {
        0x75f1a8: 'c7 05 74 c7 a6 00 f8 be a6 00',  # pointer to presentation parameters
        0x75fdab: 'ff 51 40 85 c0 7d 0e',  # final CreateDevice and result branch
        0x75e242: '8b 15 74 c7 a6 00 52 a1 60 c7 a6 00 50 e8 7c 31 fc ff 83 c4 08',
        0x7213dd: '8b 75 0c 57 b9 0e 00 00 00 bf 20 eb d6 00 a3 e0 d9 d6 00 f3 a5',
        0x775ad2: 'ff 91 a8 00 00 00',  # EndScene
        0x775aee: 'ff 51 44 89 45 fc',  # Present and saved HRESULT
        0x775af4: 'a1 f8 c7 a6 00 83 e0 01 74 3a',
        0x775afe: '0f b6 0d 58 12 a7 00 85 c9 75 2f 83 7d fc 00 74 29',
        0x775b0f: 'c6 05 58 12 a7 00 01 8b 15 74 c7 a6 00 52',
        0x775b1d: 'a1 60 c7 a6 00 8b 08 8b 15 60 c7 a6 00 52 ff 51 40',
        0x775b2e: '6a 02 e8 cb af fe ff 83 c4 04',
        0x760b10: '8b 45 08 50 8b 0d c0 c7 a6 00 e8 31 00 00 00 b0 01',
        0x760b50: '55 8b ec 51 89 4d fc 8b 45 fc 8b 08 0b 4d 08 8b 55 fc 89 0a 8b e5 5d c2 04 00',
        0x49b294: 'ff 52 48 43 83 fb 05 0f 8c 73 ff ff ff',
        0x49b2c9: '6a 01 68 ae 00 00 00 e8 8b 4b 28 00 83 c4 08',
    }
    for va, hexbytes in receipts.items():
        expected = bytes.fromhex(hexbytes)
        assert read(va, len(expected)) == expected, hex(va)
    edges = {0x75e24f: 0x7213d0, 0x775b30: 0x760b00, 0x760b1a: 0x760b50, 0x49b2d0: 0x71fe60}
    for site, target in edges.items():
        op, rel = struct.unpack('<Bi', read(site, 5))
        assert op == 0xe8 and site + 5 + rel == target
    print(f'Display lifecycle: {len(receipts)} instruction receipts, {len(edges)} direct call edges PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
