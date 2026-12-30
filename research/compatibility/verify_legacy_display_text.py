"""Pinned launcher form, colour-mode and TTextInput evidence; no game execution."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',
     0x758530, 89, 0xa6b0f0, '758a9e 75926b 759277', '758ad4 759290 759299 7592b1 7592b9 7592dd',
     0x8af7e8, 0x4c0580, 0x4c11d0, 0x4c061e, 0x4c0682, 0xd5d880, 0x5758d0, 0x4bffa0),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',
     0x7439f0, 95, 0xa4f798, '743b78 743b88 744133', '743ba3 743bb5 743dd6 74414e',
     0x898528, 0x4c0440, 0x4c1080, 0x4c04de, 0x4c0542, 0xb63a90, 0x57617f, 0x4bfe60),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',
     0x771530, 95, 0xa87ba0, '771708 771718 771cc7', '771733 771745 771966 771ce2',
     0x8ca3c0, 0x4c4840, 0x4c5480, 0x4c48de, 0x4c4942, 0xb9d480, 0x58324f, 0x4c4260),
)
SPANS = (
    '''75926a 119 c2a6a895e3b12f66ca5279d05ec96214ab7e72eb9ba042fabc4cacb9dd9359fb
4c0580 264 5f929b8fa6162520758c9887a786ca8bb1c543ff8020563e15fca147c6e58dfa
5758d0 40 5385e74227d85bfb99a698449d013de35cb43f1e808a02574f12aa612bd5127b''',
    '''743b6c 77 f7f15ae19b3503db6a3d3721a839cc69b226c1bfdd204760662d89c490acc30a
743dd4 11 5e05c292a70ffe367d4270d12024f645d7a6072429e37a0ccdd4d6eca4483e03
4c0440 264 d42fdd9beb94f5b3aa391fef2455a7cca36cc2ddc9a19be7933ca60ce8c63f1e
57617f 40 692fd1b4ce76c9647006f425e4317d3e0e2b1d6513344ca286f21d7b79f73acd''',
    '''7716fc 77 8fae81ea5542f81e5ba4376f3cab3ded852ea39add1ad8e187fc4d2593f0cc5c
771964 11 eca549d9883dc4d0e34c43763e56a5d6de12ae05db235db18f34378dfb6515af
4c4840 264 96e918b5fdc559a7acf15be0254975f0af4dc9562b6169e0f191108bf4c04ef7
58324f 40 20e5753105414d16353ef812538542eb45d744e775119e907a626f168bb8e318''',
)
OPTION_SPANS = '''4055dc 128 87874340dc4f8cb956318060a7588c574bb627e0f9a76b88050abd2b69cf1554
4056ee 127 ba3247daeb0102f0324b5e25055cba6ccc04153c8ca76631e0e7c792a8acbadb
4068a2 70 f78cc573b8fd6a31c33cb6c56be0b2692a8c7ab5a396407e4ffacc195b31f165
40698e 76 7b52a62f149d5862b16183a74bcf09792bf8977e3feda516518d3e8f9c3d431d
404694 352 60a2f4bfeaad74b847f5a5c5ddc2a9d74e7d499da761b7153d91e487556ca73a
404540 339 ddf6209ad59970e0bbad05e6c21a81e364cfb5b5b7cff83d4b763c5b83e47e6a
4040dc 43 824c37f3b7e32de22e86af5f5e9356f80bdc7755a332d0a8ca8a7f028e176112
4047f4 57 f315dc1ab0414bb5e91283b659947588a7696dcd72a9dd8e19fa371a31d8ad54
402c00 13 d04f8ee04909b1185bd8630259267ba1b2902437411275caa3d5b46685daf8a7
404eeb 40 35e55d85e3139fcd1b90e88410b4dd0f0a675593031a92bb0ddf021d78d0caa1
4035d4 43 b01fcb32313903ee7a42f66e89c42db2c2e6be3ff8ed19ad3a5278c8fc8176f8
408f3c 42 19679dace190c0ba009c4356e89ca0fc1c8b40b947c43faa106aca51fbf4be34
4b7922 398 265f7e886b08ee19adbc50e1c7d35df9cddaa1da19a586d8ef07d4e72f9a6c1c
4b6366 109 344da283f6e6ed67f0d7c77f2ac95701851e56242b14a96bbfa8839d125cceb9
49c91b 16 0665d73d7105532ceeb3f86e9d8ffc7c62a29664c465b3dcf40ba7ea1eab6f0a
49da7f 88 598c663a6aeac37141f793187d4edd6b40b22723f80763b78e54311b7b4f8c05
49a5d0 84 30179f195a59daee3a599e5548b656c58b71ba29b29c5cd3399fd0f31bbdc350
4b7328 167 f8beac5658fa79c3790c17a9fda6a2b5c9eb5d5ceb112962fbe1ae862c26e3bd'''


class Image:
    def __init__(self, data, sha):
        assert hashlib.sha256(data).hexdigest() == sha
        self.data = data
        pe = struct.unpack_from('<I', data, 60)[0]
        assert data[pe:pe+4] == b'PE\0\0'
        base = struct.unpack_from('<I', data, pe+52)[0]
        first = pe+24+struct.unpack_from('<H', data, pe+20)[0]
        self.sections = []
        for i in range(struct.unpack_from('<H', data, pe+6)[0]):
            _, rva, size, raw = struct.unpack_from('<4I', data, first+40*i+8)
            self.sections.append((base+rva, size, raw))
        self.start, size, raw = self.sections[0]
        self.code = data[raw:raw+size]

    def read(self, address, size):
        for va, length, raw in self.sections:
            if va <= address and address+size <= va+length:
                pos = raw+address-va
                return self.data[pos:pos+size]
        raise ValueError(hex(address))

    def u32(self, address):
        return struct.unpack('<I', self.read(address, 4))[0]

    def literals(self, address, section=0):
        va, size, raw = self.sections[section]
        return [va+m.start() for m in re.finditer(re.escape(struct.pack('<I', address)), self.data[raw:raw+size])]

    def calls(self, address):
        return [self.start+i for i in range(len(self.code)-4) if self.code[i] == 0xe8 and
                self.start+i+5+struct.unpack_from('<i', self.code, i+1)[0] == address]

    def edge(self, site, target):
        op, rel = struct.unpack('<Bi', self.read(site, 5))
        assert op == 0xe8 and site+5+rel == target

    def spans(self, spans):
        for line in spans.splitlines():
            va, size, sha = line.split()
            assert hashlib.sha256(self.read(int(va, 16), int(size))).hexdigest() == sha, va


def game(data, index):
    sha, getter, count, color, color_refs, wrap_refs, vt, ctor, init, init_call, pub, owner, use, target = PROFILES[index]
    p = Image(data, sha)
    assert len(p.code) == (0x44f800, 0x43c000, 0x46a000)[index]
    for addr, refs in ((color, color_refs), (color+8, wrap_refs)):
        assert p.literals(addr) == [int(x,16) for x in refs.split()]
        assert all(not p.literals(addr, s) for s in range(1,len(p.sections)))
    calls = p.calls(getter)
    assert len(calls) == count
    for site in calls:
        assert all(struct.pack('<I', off) not in p.read(site+5,32) for off in (0x638,0x640))
    p.spans(SPANS[index])
    col = p.u32(vt-4)
    assert p.read(col,12) == bytes(12)
    assert p.read(p.u32(col+12)+8,19) == b'.?AVTTextInput@@\0' + bytes(2)
    assert p.read(ctor+0x28,6) == b'\xc7\x06'+struct.pack('<I', vt)
    p.edge(init_call, init)
    assert hashlib.sha256(p.read(init,79)).hexdigest() == '92ea1843dccb1800a3254488268cff66c81ac0d46591d4481705ffa851d7bcc3'
    assert p.read(init+0x3b,20) == bytes.fromhex('c7864006000080020000c7864406000002000000')
    assert p.read(pub,6) == b'\x89\x35'+struct.pack('<I',owner)
    assert p.read(use,5) == b'\xa1'+struct.pack('<I',owner)
    assert p.read(use+19,16) == bytes.fromhex('8b88440600008b804006000050518bc6')
    p.edge(use+35,target)
    print(f'Game {index}: {count} getter candidates, exact field scans, TTextInput owner/init/call PASS')


def option(data):
    p = Image(data, '092c0c9d85681ac740534b83f1b67ebdcfa0230aed32a796c53603e1ec62de9f')
    p.spans(OPTION_SPANS)
    assert p.calls(0x404694) == [0x402c08,0x40481c]
    assert struct.unpack('<21I',p.read(0x49a5d0,84)) == (640,480,60,800,600,60,1024,768,60,1280,960,60,1280,1024,60,1280,720,60,0,0,0)
    assert p.read(0x49a832,12) == b'16bit\x0032bit\x00'
    assert p.read(0x4990e0,6) == bytes.fromhex('ff25bcca4a00')
    for va, key, ref in ((0x49aa8a,b'COLOR_MODE',0x4055dd),(0x49ad64,b'COLOR_MODE',0x4068b6),
                         (0x49aaad,b'WORDWRAP',0x4056f1),(0x49ad87,b'WORDWRAP',0x4069a2)):
        assert p.read(va,len(key)+1) == key+b'\0' and p.literals(va) == [ref]
    group = p.read(0x4b7922,398)
    assert b'\x07Visible\x08\x00' in group
    for caption in (b'\x06\x03OFF',b'\x06\x02x2',b'\x06\x02x4'):
        assert b'\x07Caption'+caption in group
    assert p.read(0x49c91b,14) == b'\x09CheckBox4'+struct.pack('<I',0x350)
    assert 'グローバルフォーカスサウンド'.encode('utf-16le') in p.read(0x4b6366,109)
    assert b'\x03Max\x02\x02' in p.read(0x4b7328,167)
    assert b'ANTIALIASING\0' not in data
    print('Option: 18 pinned spans, mode table, 2 builder calls, 4 key refs and hidden AA/form metadata PASS')


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        off = z.read('PsuIlluminusOff.exe')
        on = z.read('PsuIlluminus.exe')
        assert on == z.read('PsuIlluminus_Clementine.exe')
        option(z.read('option.exe'))
    for i, data in enumerate((off,on,Path(sys.argv[2]).read_bytes())):
        game(data,i)
