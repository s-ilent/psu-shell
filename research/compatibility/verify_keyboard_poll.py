"""Pinned keyboard polling, translation and repeat receipts; read-only."""
import hashlib
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', 0x85a220, 0x859bc0, 0x8870f8, 0x85a320, 0x7738d0, 0x773700, 0x853318, 0x77390f, 0x77394d, 0x75bb71, 0x75b480),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', 0x8422b0, 0x841c98, 0x86fbf0, 0x8423b0, 0x756b10, 0x756bc0, 0x83f304, 0x756b2f, 0x756b4e, 0x745e55, 0x745b00),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda', 0x870280, 0x86fca0, 0x89dc08, 0x870380, 0x783ad0, 0x783b80, 0x86d304, 0x783aef, 0x783b0e, 0x773a05, 0x7736b0),
)
SPANS = (
    '''75b5e0:22:299dd96154f4cb7b2df63016dc00fb77
75b6a0:3f:935e68028fbdad47ef003cdf9713df0c
75b730:66:f29dc5a30c6e667a637ad97e3aedd967
75b880:1c:3ba48219e182a493c468e0e860de0341
75b8f0:b4:ea3933eb469e76908b7a6dff425b8206
75b9b0:20e:5c1f2ccacdd7d982dea1729792516a34
75bac0:63:bfebc7c16b0239f6c3a2a9bd9f74aa07
75bb30:d3:a5724e9058c3032d8704ce9556000541
75b480:10:9a6f7df56b9665a5932925900ba3b29c
75b4c0:17:904dcd33575f4b51e4a6aaf7f2c1c9cb
773700:67:b67841a1b26b8363d0b6c99e8c67b092
7737e0:e7:d5b58a9d7568c3190782166401d13f7c
7738d0:f5:c9a0e85eb53788eeadcb83667167f308
4bb500:5f:0f376337f92adf13619cd6b9e781c9b4
5ed758:4a:be1dfb21bbff57763fb51731455bb7eb
75b460:14:24791a0b09385057aa412c0c8e2b3108
757670:14:000e1cc782bfb485ac4272a5d106740e
753b50:21:b7c54a434a365d9a2dccb66a9ada9309''',
    '''7460a0:16:dc25c4928d37e59abd82047680254ba1
745bc0:23:850313e748b7ef4d817748d97efef9d8
745c20:35:392f0551a68c20bb2c805844c171ff40
745d00:18:2616d90bce4b89957cc40dbdb76a56cc
745d70:67:c43dc46e6c37d216b2c085de6b9e149c
745f20:174:2680c6a316df738eaa7bb472fc7c9863
745de0:31:75186d84c6492a1dc070fc0e79b34fb4
745e20:72:c303e9e0d05b5bf8d3ed27763a8dfd8d
745b00:10:60e2e43c6d2609c3061823fd749022a3
756bc0:60:8a3224e73a8b48bd0b47a648f4324896
756a00:10f:d74adfa30b3feba5555396a0cc48cbb2
756b10:85:475353d957f604ac6395038cffb5db64''',
    '''773770:23:24c0097ed75042775240754c04f0a98a
7737d0:35:53366da5b7ada86df74aeae445603abf
7738b0:18:3f21237c7b302f86233e4916076f9a36
773920:67:44b6487d622fc13a09fee74d312d0570
773ad0:174:eab2cfe7de8d88d96f975194931ca3d4
773990:31:8f5a1057d3b8d4897e0aa48a3816ba9a
7739d0:72:4b24e45f6109fb352854ad2c3ab8327b
7736b0:10:c7c2964bd478abb544c73edb27cd283f
783b80:60:dbee9f0b2fb0d88973e410a5e73eccb8
7839c0:10f:fad0506280369545b9cea402fe730df6
783ad0:85:53ebcf7ae879234a71697a9a0f7fbaa8''',
)


def verify(data, index):
    sha, table, defaults, tokens, vt, poll, publish, iat, keycall, focuscall, repeatcall, step = PROFILES[index]
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I', data, 60)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I', data, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<4I', data, first+40*i+8) for i in range(struct.unpack_from('<H', data, pe+6)[0])]
    def read(a, n):
        for _, v, length, off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos = off+a-base-v
                return data[pos:pos+n]
        raise ValueError(hex(a))
    def u32(a):
        return struct.unpack('<I', read(a,4))[0]
    def edge(a, target):
        op, rel = struct.unpack('<Bi',read(a,5))
        assert op == 0xe8 and a+5+rel == target
    for line in SPANS[index].splitlines():
        a,n,d = line.split(':')
        assert hashlib.sha256(read(int(a,16),int(n,16))).hexdigest()[:32] == d
    vk = read(table,256)
    assert hashlib.sha256(vk).hexdigest() == '67beed948b4afebcd9440dda48c6dd03baf6c555855303107a73bbc333336e1c'
    assert len(set(vk)-{0}) == sum(bool(v) for v in vk) == 109
    names = {i:read(p,32).split(b'\0')[0].decode('ascii') for i,p in struct.iter_unpack('<II',read(tokens,960))}
    assert [names[i] for i in range(1,120) if i not in vk] == ['EQUALS','APOSTROPHE','GRAVE','OEM_102','ABNT_C1','ABNT_C2','UNDERLINE','STOP','UNLABELED','NUMPADENTER']
    assert hashlib.sha256(read(defaults,224)).hexdigest() == 'e184f84851938f98c3301a4b0673eca6d48370f10e3d74c111cef65cf60f8e9d'
    assert struct.unpack('<3I',read(defaults,12)) == (0xffffffff,15,21)
    assert (u32(vt+4),u32(vt+8)) == (poll,publish)
    imports = {}
    desc = base+struct.unpack_from('<I',data,pe+128)[0]
    while True:
        lookup,_,_,dll,thunk = struct.unpack('<5I',read(desc,20))
        if not dll: break
        j=0
        while True:
            v=u32(base+(lookup or thunk)+4*j)
            if not v: break
            if not v>>31: imports[base+thunk+4*j]=read(base+v+2,80).split(b'\0')[0]
            j+=1
        desc+=20
    assert imports[iat] == b'GetKeyboardState' and imports[iat-4] == b'GetFocus'
    assert read(keycall,6) == b'\xff\x15'+struct.pack('<I',iat)
    assert read(focuscall,6) == b'\xff\x15'+struct.pack('<I',iat-4)
    edge(repeatcall,step)
    if index == 0:
        edge(0x75b489,0x75b4c0)
        edge(0x5ed79a,0x75b460)
        edge(0x75b46d,0x757670)
    print(f'Profile {index}: VK map, repeat defaults, poll vtable, imports and repeat-step edge PASS')


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe')
        on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for i,data in enumerate((off,on,Path(sys.argv[2]).read_bytes())):
        verify(data,i)
