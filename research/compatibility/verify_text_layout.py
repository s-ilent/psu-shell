"""Pinned text layout control and centering receipts; no native execution."""
import hashlib
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0,0,
     '23044ea3ce74450a7f1696b46ad5dade21980e454db91abefc4b1a6e7ecd1bba 1ce7907296f27897ac99e9d307d0132d81ad4335f00c23b2905550eeb94d51d8 4f6c8db3a7af5c583b2a520f7c53a7a1c4d9fe9237e9aae081f7601a2283e044 90df602bdf6cc8591764b591f564e413d0809a0c3629f3886b937672ffbc2bdb d2cb43c4950b5e0e3420341b27b0d59ace6f14975fbc9ad6ad727319dc9bf0bb ae4ff8425509c8541af6950a7e2911757c8f4625091e7c852f41ea2bbb61710b 7bb9987d13f487782e29341a297310843e707e1907242afb6251634732607c7c'),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',-0x1a0,-0x1a0,
     '9e4aa58f113ffb006dd5fad48887e4568f1d0ac1b27cf362af88c44899245fde f22d0d610577e3ba1ec1d4917c34aafa60abbc946e73f0f0ec939f84bbe9e102 38f738bf1eb4c308aa49fab09c62ba9a09b5973ef43aebc4d6511caca677fc22 34a26c20b09a88c5dd6f9f37fde5a6455e8c66a84b722aeb51c42478e52c0910 0eddfbf2202c8aaf02c2d853ded1dbe0c9fffcde13f40af065be1a7122cb6ac5 94295a7b3cef513bf28ddffb0c30dd26c5595c8d0efaae10128391d6b35e7dd5 c6fd1c9ee119126714c82d6ad50d9393c9c28f2330c95a5eb63864c90bad9be4'),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0x32b0,0x3280,
     '14e74b30edfdb98f14de33a5084b7a28c52e0ac76737d65ae8b32c0892d68d11 97b6e27cdeb1e44641402645c139d67a4d5a9c98503a558a3463e8237251027f 2595b7838a850c9100c9e81aa7cb9261e70a3a120dbee9663195345d53462863 4be3aa028634d227c0108de3bbfc896d27a6b29769e66a6b64e4576af70680d7 e75542684a6c416af55b7a4fa02855e2a3263bea3824a0c29128ef3fb230ac23 e45d5940c16bc51d442a493ba78b5a27519def7c239fb14fa0eff7973726ad4e 0ffc0f923687f0e65897361f888b9e97109fafabe9c4c98cfd5f6e9720e938a2'),
)


def verify(data, profile):
    sha,d,m,hashes = profile
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I',data,60)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I',data,pe+52)[0]
    first = pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections = [struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    def read(a,n):
        for _,v,length,off in sections:
            if base+v <= a and a+n <= base+v+length:
                p=off+a-base-v
                return data[p:p+n]
        raise ValueError(hex(a))
    def edge(a,t):
        op,rel=struct.unpack('<Bi',read(a,5))
        assert op==0xe8 and a+5+rel==t
    def constant(a,x):
        ptr=struct.unpack('<I',read(a,4))[0]
        assert struct.unpack('<f',read(ptr,4))[0]==x
    spans=((0x4b91d0+d,136),(0x4b9260+d,110),(0x4b92d0+d,66),(0x4b9c60+d,444),(0x4b8204+m,152),(0x4b82d0+m,204),(0x4b8503+m,86))
    for (a,n),h in zip(spans,hashes.split()):
        assert hashlib.sha256(read(a,n)).hexdigest()==h,hex(a)
    targets=tuple(a-d for a in struct.unpack('<12I',read(0x4b9228+d,48)))
    assert targets==(0x4b91ff,0x4b91f6,0x4b91ed,0x4b91e4,0x4b921d,0x4b9214,0x4b9220,0x4b9220,0x4b9220,0x4b9220,0x4b921d,0x4b9214)
    for a,t in ((0x4b8396,0x4b91d0),(0x4b824d,0x4b9260),(0x4b853b,0x4b9260),(0x4b832c,0x4b92d0),(0x4b833c,0x4b9c60),(0x4b82d0,0x4b94a0)):
        edge(a+m,t+d)
    for a,t in ((0x4b9286,0x4b92d0),(0x4b9296,0x4b9c60),(0x4b92e6,0x4b9c60)):
        edge(a+d,t+d)
    for a,x in ((0x4b9263,1.0),(0x4b92a1,640.0),(0x4b92b7,0.5),(0x4b92ff,0.0)):
        constant(a+d,x)
    constant(0x4b821e+m,2.0)
    constant(0x4b8518+m,1.0)
    print(f'PASS: layout {0x4b91d0+d:08X}, seven spans, twelve jump entries, nine edges, six constants')


if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe')
        on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES):
        verify(data,p)
