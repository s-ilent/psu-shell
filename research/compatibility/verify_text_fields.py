"""Pinned character-name/chat editor limits and insertion modes; read-only."""
import hashlib
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

# File hash, name setup capacity store, chat setup, bounded copy, line-fit,
# insertion, insertion caller, name callbacks, chat callback, mode setup.
PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', 0x5aa6f2, 0x4bedf0, 0x4bfd60, 0x4bffa0, 0x4c0080, 0x4c0867, 0x5a8160, 0x5a8600, 0x4bd9c0, 0x5aa690),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', 0x5ab262, 0x4becb0, 0x4bfc20, 0x4bfe60, 0x4bff40, 0x4c0727, 0x5a8c90, 0x5a9130, 0x4bd8b0, 0x5ab200),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda', 0x5bbaf0, 0x4c2f70, 0x4c4020, 0x4c4260, 0x4c4340, 0x4c4b27, 0x5b9520, 0x5b99f0, 0x4c1ad0, 0x5bba8b),
)
FIT_HASHES = ('9d20114acd1f92a51360e4f7af07654b6bf9e07029d3db6fc3ed1616466f04f4', 'a47bc5e7262b9ec81e05542ca32a8d58da11e87bc9a2013441570db2937f1049', '5d5f2ecb2dfc1f03d884111f792770e7aacc70291f01746ca049130f068db45f')


def verify(data, i):
    sha, name, chat, copy, fit, insert, caller, cb1, cb2, send, mode = PROFILES[i]
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I', data, 60)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I', data, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<4I', data, first+40*j+8) for j in range(struct.unpack_from('<H', data, pe+6)[0])]
    def read(a, n):
        for _, v, length, off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos = off+a-base-v
                return data[pos:pos+n]
        raise ValueError(hex(a))
    def check(a, h):
        b = bytes.fromhex(h)
        assert read(a,len(b)) == b, hex(a)
    def u32(a):
        return struct.unpack('<I',read(a,4))[0]
    def edge(a, t):
        op,rel = struct.unpack('<Bi',read(a,5))
        assert op == 0xe8 and a+5+rel == t, hex(a)
    # Name: 216 logical pixels, 1 line; 32/32/63 WORD capacities.
    check(name-63, 'b8d8000000')
    check(name-53, '8bc6')
    assert u32(name-45)==cb1 and u32(name-35)==cb2
    check(name,'ba20000000741189901c0600006689585666899856040000')
    check(name+34,'89512066899962020000')
    check(name+48,'c780200600003f00000066899894020000')
    # Chat: 180 logical pixels, 3 lines; 80/80/159 WORD capacities.
    check(chat+0x80,'c78640060000b4000000')
    edge(chat+0x8a,fit)
    check(chat+0xbe,'c7864406000003000000')
    edge(chat+0xc8,fit)
    assert u32(chat+0xf2)==send
    check(chat+0x102,'c7861c0600005000000066899eb600000066899eb6040000')
    check(chat+0x123,'c7402050000000668998c2020000')
    check(chat+0x137,'c786200600009f00000066899e54030000889e81060000')
    # Common bounded copy and text insertion/case filtering bodies.
    for a,n,h in ((copy,67,'707ac12d2d8f1e7cfa21120fa8f538f652a4f63644547c497cf607b94a3df7a3'), (fit,158,FIT_HASHES[i]), (insert,284,'51b1f2e27d4367a370e426e1e165a7deb7647243f7d6cab1f2d22b9a4f933e95'), (insert-64,52,'1c1272050a21d7ec85837019f3f04813988d39406edb19068f5b9367e603d25e'), (insert+0x130,115,'17128dca09ea06d3fa585746707b8323cef7d706b3e99b61ec5b86604c72cf7f'), (caller-25,47,'3d2a8ce68a102ed60e30b86c822d6ea426106d4585362a6b142e581555fedcfc')):
        assert hashlib.sha256(read(a,n)).hexdigest()==h, hex(a)
    edge(caller,insert)
    check(cb1+0x2a,'b840000000')
    check(cb2+0x2d,'b840000000')
    check(send+0x42,'b8a0000000')
    for a in (cb1+0x1a,cb1+0x2f,cb2+0x1a,cb2+0x32,send+0x4d):
        edge(a,copy)
    check(mode+5,'83c804e8' if i==2 else 'e8')
    print(f'Profile {i}: name/chat capacity, layout, callbacks and insertion policy PASS')


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe')
        on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for i,data in enumerate((off,on,Path(sys.argv[2]).read_bytes())):
        verify(data,i)
