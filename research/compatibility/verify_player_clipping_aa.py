"""Pinned player distance/direction and original presentation AA receipts."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

# SHA, runtime base, classifier, threshold global, threshold init, angle helper,
# constructor threshold, presentation record, AA stores, device create calls.
PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',
     0x9a3aec, 0x4f2f10, 0xd619e8, 0x84eaf0, 0x71acc0, 0x4f2bf0,
     0xa6bef8, 0x75f403, (0x75fd07, 0x75fdab)),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',
     0x992f84, 0x4f2b30, 0xb67c00, 0x83b3d0, 0x716ff0, 0x4f2810,
     0xa504c0, 0x748c33, (0x74779b, 0x747826)),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',
     0x9caa54, 0x4fd490, 0xba1648, 0x868710, 0x7449e0, 0x4fd16f,
     0xa888c8, 0x776803, (0x77536b, 0x7753f6)),
)
# Classifier, camera refresh, full D3D setup, two CreateDevice paths.
SPANS = (
    '''4f2f10 287 60ca22b2eaf86c54ea0ca69a145bf8257f4bfca783380f8fd957ecfc3361f82c
4f2cb0 292 8204e4f24556b22739b8700d75ac7c897ec575a138a819c8a6ad10f860ffee99
75f0f0 831 e9eedb618c542898b6f6a1de4550623f7ec5b762fe52a0a8e41a8e571c4e1ba6
75fcd8 214 94daeebc9aa8fd1c1bedc76b177c10d9ecccd6bc6908f3e47692592ff9188999''',
    '''4f2b30 287 eb546c0535177752b69fb50753bb32db4235bf29968bc9e4050b61e8500884a4
4f28d0 292 198cd3eaa660ab01013828180b0c312b14660d06b7ad165ca17961c9b020372f
7489c0 660 d9a42cf63141e2c83f9cbfa9208578f4788d4d1ca20d669e280a1ae75b399ded
747786 163 7a6b2136fb67928dd6915416c4a8fffdbb4512bd6759f23b467ab16ae11c1e67''',
    '''4fd490 287 3e26a4811783cd8a9152f85e8bb44bddffd78e746df76b46bf1eabd42100075b
4fd230 292 773d32a6efd5ae251da61edd32990a94320e845e206f0bf6a90da7913550ef36
776590 660 478cfeaed3dbd84f57edd80586a7b6472019f7dabf190a0c12d57cb03ca2bb39
775356 163 3900a87e33720b92e88fb61d1ced77c3ea177a99b65d1c259940f8f37f101dd7''',
)


def verify(image, index):
    sha, runtime, lod, threshold, init, cosine, ctor, present, aa, device_calls = PROFILES[index]
    assert hashlib.sha256(image).hexdigest() == sha
    pe = struct.unpack_from('<I', image, 60)[0]
    assert image[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I', image, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', image, pe+20)[0]
    sections = [struct.unpack_from('<4I', image, first+40*i+8)
                for i in range(struct.unpack_from('<H', image, pe+6)[0])]
    _, rva, size, raw = sections[0]
    assert rva == 0x1000 and size == (0x44f800, 0x43c000, 0x46a000)[index]
    start, code = base+rva, image[raw:raw+size]

    def read(a, n):
        for _, v, length, off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos = off+a-base-v
                return image[pos:pos+n]
        raise ValueError(hex(a))

    def u32(a):
        return struct.unpack('<I', read(a, 4))[0]

    def literals(a):
        return [start+m.start() for m in re.finditer(re.escape(struct.pack('<I', a)), code)]

    for line in SPANS[index].splitlines():
        a, n, digest = line.split()
        assert hashlib.sha256(read(int(a,16), int(n))).hexdigest() == digest, a
    for i, (value, offset) in enumerate(zip((10000.,160000.,360000.,1000000.), (0x49,0xcc,0xe1,0xf9))):
        addr, writer = threshold+4*i, init+16*i
        assert read(writer, 11) == b'\xc7\x05'+struct.pack('<If',addr,value)+b'\xc3'
        assert read(lod+offset-2,6) == b'\xd8\x1d'+struct.pack('<I',addr)
        assert literals(addr) == [lod+offset,writer+2]
    assert read(lod+0x120,64) == bytes.fromhex('83ec0c558b6c2418578bf985ff0f8c3201000083ff020f8f290100008b484869c9100800008d4401508d88e80700008d90d4070000894c240c8b0883f9648954')
    assert read(ctor,7) == bytes.fromhex('c746448fc2353f')
    assert read(cosine,18) == bytes.fromhex('8b442404050040000089442404e98effffff')
    table = u32(cosine-0x60+0x21)
    assert hashlib.sha256(read(table,4100)).hexdigest() == '3acbb71a623df2d12dc44e34a48caf049d0e50560593ed003ca15d827947feed'
    refresh = lod-0x260
    assert read(refresh+0xc6,1) == b'\xe8'
    assert refresh+0xcb+struct.unpack('<i',read(refresh+0xc7,4))[0] == cosine
    assert struct.unpack('<f',read(u32(refresh+0xea),4))[0] == 1.0
    assert struct.unpack('<f',read(u32(refresh+0xf8),4))[0] == -12.5
    for member in (0x10,0x14):
        address = present+member
        site = aa+(member-0x10)//4*(10 if index==0 else 6)
        expected = (b'\xc7\x05'+struct.pack('<II',address,0) if index==0
                    else b'\x89\x35'+struct.pack('<I',address))
        assert read(site,len(expected)) == expected
        assert literals(address) == [site+2]
    for i,site in enumerate(device_calls):
        assert read(site,3) == (b'\xff\x50\x40' if index==i==0 else b'\xff\x51\x40')
    assert not literals(runtime+0x24) and not literals(runtime+0x2c)
    print(f'Profile {index}: four thresholds, 100-record insertion boundary, angle table, camera refresh and AA device initialization PASS')


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        off = z.read('PsuIlluminusOff.exe')
        on = z.read('PsuIlluminus.exe')
        assert on == z.read('PsuIlluminus_Clementine.exe')
        for file, sha in (
            ('option.exe','092c0c9d85681ac740534b83f1b67ebdcfa0230aed32a796c53603e1ec62de9f'),
            ('online.exe','571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc'),
        ):
            data=z.read(file)
            assert hashlib.sha256(data).hexdigest()==sha
            assert all(key not in data for key in (b'ANTIALIASING\0',b'SHADOW_OBJ\0',b'SHADOW_TARGET\0'))
    for i,image in enumerate((off,on,Path(sys.argv[2]).read_bytes())):
        verify(image,i)
    print('Two launcher identities and absence of three hidden key literals PASS')
