"""Read-only settings comparison of three pinned game executables."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

# sha256, config getter, getter call count, runtime base, init copy span,
# motion predicate, predicate caller, three absolute motion operands.
PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',
     0x758530, 89, 0x9a3aec, 0x5cb6d5, 0x4f52b0, 0x4f6b21,
     (0x4f5711, 0x4f5e6a, 0x555729)),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',
     0x7439f0, 95, 0x992f84, 0x5cc175, 0x4f4f20, 0x4f6791,
     (0x4f5381, 0x4f5ada, 0x5562d9)),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',
     0x771530, 95, 0x9caa54, 0x5de3c5, 0x4ff800, 0x501071,
     (0x4ffc61, 0x5003ba, 0x5622c9)),
)
SPANS = (
    '''5cb6d5 139 3ffcbaa9e59cfdaf1726cfc6f0009d14c9ba2aee9127dd5a127b90478ef1e50c
4f5700 188 ca6420b960fa6592ccce4a432b419eb0bf8c1767f02d2ad44168d353d0c883e0
4f5e60 70 5b897a4a55d377c20107ee636ed37bd20fb05acb82b02059958743b3535d8369''',
    '''5cc175 139 e1c764d54a6478b492b1e589bcb82008ba0c29c7ed81faea7cca4dad6f1240b1
4f5370 188 a1cafbaaa5fafc6de479361fe20cddf0370c13e0486a3ef36362069eb507e872
4f5ad0 70 86eab1ba227372746b2ae2c6dfdc66e6be4e701de835618f01ce9d6a22e9732f''',
    '''5de3c5 139 bb148103c5fe5ceeafaf8f69416a3b42281d88e000bd416e21f98c985befbe24
4ffc50 188 ce337507cd79feb943c1173243e8dadad6bad32c6d119ff9019a3de89baa9f23
5003b0 70 d9d2dc77d47ef9c3ff3eab1ef53e6723031b753506845da43770c321637075c0
771aa7 37 f1ec44d78fea3e794d0dccd45c1efc16c5827f92d35f1b9bdb41eec39d212daf
465540 50 e27fbf0a39794a92568ca82371d3b24b5720fed0e6cc43be59ca1a29650070ab
465600 19 5f2882279f45446bcb64ac6e792d1ca1b6b992695ea829232d08f67befd32fe4
465686 118 188edf3bfebda1616acc16ccda4d4f938976d66539dc367c0f797d69b224695c
469540 22 cf9bbc212322af72675d188bb0f7f61d210c85641e0f44d329eab7ac7dab04ce
477630 17 7921fa802c9ec72ac73b11bece8eeac352169bd9cc0308fabb0ac32d14772ebb
5dda2c 26 4545932494f2a314b421142aedbf8ef5e9cf5d4ee25ca0efe492641fea217613
5edf83 104 4db83043d041005e5f7d8b5892d6a65fb06d1f2945ec2287c35b71081e2888b5
5eb24f 123 dc7eab862a248ccb7cc3fb6615484220e87f28c5be7b06a3ac21258fb12fb92b
77f509 70 b101bf64889ffb081230f22bbb7cf56ad4d7f0c9aa05744e3c7a9b4f4fc026df
77f599 63 46ff887a9263f2a2c8c7d5e0fbe22a559fa73df50d7e48db5418707979cb4170''',
)
SERVER_REFS = (0x465541, 0x465601, 0x465687, 0x469542, 0x477631, 0x5dda2d)
SELECTOR_REFS = tuple(int(a, 16) for a in '''46554b 46568f 467341 46954d 475e32
478675 4786f2 478811 5dda37 5ea1ee 5ea209 5eaeb4 5eb8cd 5ec4ab 5ec4c3
5ecbb9 5ecbcd 5ed26c 5ed951 5ed965 5edb71 5edbc6 5edf85 5ee6f5 5ef2bd
5ef4ad 5ef91c 5eff98 5f04e5'''.split())


def verify(image, index):
    digest, getter, count, runtime, init, helper, caller, motion_refs = PROFILES[index]
    assert hashlib.sha256(image).hexdigest() == digest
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

    def literals(value):
        return tuple(start+m.start() for m in re.finditer(re.escape(struct.pack('<I', value)), code))

    def calls(target):
        return tuple(start+i for i in range(len(code)-4) if code[i] == 0xe8 and
                     start+i+5+struct.unpack_from('<i', code, i+1)[0] == target)

    def edge(a, target):
        op, rel = struct.unpack('<Bi', read(a, 5))
        assert op == 0xe8 and a+5+rel == target, hex(a)

    getter_calls = calls(getter)
    assert len(getter_calls) == count
    for offset, site in ((0x6bc, init), (0x6c0, init+0x22), (0x6c4, init+0x3c)):
        pattern = b'\x8b\x80'+struct.pack('<I', offset)
        assert tuple(a for a in getter_calls if read(a+5, 6) == pattern) == (site,)
    assert read(helper, 20) == bytes.fromhex('8a480784c9750a8b482885c97503b001c332c0c3')
    assert calls(helper) == (caller,)
    assert read(caller-5, 5) == b'\xb8'+struct.pack('<I', runtime)
    assert literals(runtime+0x28) == motion_refs
    assert not literals(runtime+0x24) and not literals(runtime+0x2c)
    assert literals(runtime+6) == (SERVER_REFS if index == 2 else ())
    for line in SPANS[index].splitlines():
        a, n, expected = line.split()
        assert hashlib.sha256(read(int(a, 16), int(n))).hexdigest() == expected, a
    if index == 2:
        assert literals(0xb9e5cd) == SELECTOR_REFS
        for a, target in ((0x465550, 0x4786d0), (0x465609, 0x478810),
                          (0x47763c, 0x478810), (0x5dda3c, 0x4786d0),
                          (0x5edfe6, 0x5eb1d0), (0x5eb2b2, 0x77f4f0),
                          (0x5eb2c5, 0x77f580), (0x77f543, 0x785550),
                          (0x77f5d1, 0x7740a0)):
            edge(a, target)
        vtable = 0x8dece4
        assert u32(vtable-4) == 0x93d3a0
        assert u32(0x93d3a0+12) == 0x9d39b8
        name = b'.?AVTMemoryCardNetworkStorageEvent@@\0'
        assert read(0x9d39b8+8, len(name)) == name
        assert (u32(vtable), u32(vtable+4)) == (0x5ebc90, 0x5ebdf0)
    print(f'Profile {index}: {count} getter candidates, {len(motion_refs)} motion operands, '
          f'{len(literals(runtime+6))} SERVERSAVE operands, {len(SPANS[index].splitlines())} spans PASS')


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as archive:
        offline = archive.read('PsuIlluminusOff.exe')
        online = archive.read('PsuIlluminus.exe')
        assert online == archive.read('PsuIlluminus_Clementine.exe')
    for i, image in enumerate((offline, online, Path(sys.argv[2]).read_bytes())):
        verify(image, i)
