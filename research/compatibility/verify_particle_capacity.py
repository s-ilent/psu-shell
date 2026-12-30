"""Read-only emitter capacity, allocation, depth attenuation and retirement receipts."""
import hashlib
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
 ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0,0x4ae742,0x863cb4,0x8ae04c,0x7eb44c,0x7eb600,'09fac1bf92843cf6aa3df4ec29da0dd2 b485b93db1c9d051fa915bb24e2c0d14 ba9fed3eccc5f70e3248b52697638604 f354c5cba16177270055fb8311f21854 a0d3eaf824f487b3677c5e814fc8678c 0c2bad73825d561ab695cbbe38a89e4d 481eeb46b29145d4a339d96651e4d493 6b4371fbcaa8c3733a76ae787e92e1d6 bed7e9a086b34d1b9869d29985f35273 fa2a5128714e9b624d8c714e0a3fbdcb'),
 ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',-0x1e840,0x4ae6a2,0x84bb6c,0x896d84,0x7ccd74,0x7ccf20,'846603b10ae1f317550c3a2a4f138b06 b485b93db1c9d051fa915bb24e2c0d14 4c1cf49a3bf0d54cf76cbef47b4923e9 7360fd79fab165424a9522ad261f2ad1 0b43eb825a45bcb5f1dc3293829fe660 0c2bad73825d561ab695cbbe38a89e4d 481eeb46b29145d4a339d96651e4d493 2236c26d5eeaadafaf4b9a68fe9488d7 dbe2650ac4bb963f22cf338d4a4c7c3b ca5c2f86397dc826f4c2a580f016d1d7'),
 ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0xe620,0x4b18d5,0x879b74,0x8c8b6c,0x7f9d44,0x7f9ef0,'dd6c9736aedb07d36a4e7957d8da3cfe b485b93db1c9d051fa915bb24e2c0d14 4a121ca7aaa5e493b8bf89a360ff7100 9f33e0db3bb22ddf207c9affaa31757e 62c07e3202fe549f824125aee94dc075 0c2bad73825d561ab695cbbe38a89e4d 481eeb46b29145d4a339d96651e4d493 a7772563fb1a47d3185d584fc962af7d d78da22b2021c0298801476d62d5c903 60dc6d6c6e27d7267f6cdab336c26be7'),
)


def verify(data,p):
    sha,d,threshold,vt,system,convert,fraction,hashes=p
    assert hashlib.sha256(data).hexdigest()==sha
    pe=struct.unpack_from('<I',data,60)[0]
    base=struct.unpack_from('<I',data,pe+52)[0]
    first=pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections=[struct.unpack_from('<4I',data,first+40*i+8) for i in range(struct.unpack_from('<H',data,pe+6)[0])]
    def read(a,n):
        for _,v,l,o in sections:
            if base+v<=a and a+n<=base+v+l:
                pos=o+a-base-v;return data[pos:pos+n]
        raise ValueError(hex(a))
    def u32(a):return struct.unpack('<I',read(a,4))[0]
    def edge(a,t):assert read(a,1)==b'\xe8' and a+5+struct.unpack('<i',read(a+1,4))[0]==t,hex(a)
    spans=((0x7c38e8,58),(0x7c3aed,64),(0x7c6209,113),(0x7c6275,105),(0x7c3de6,95),(0x7c3ed0,12),(0x7c3f4c,16),(0x7c43dc,63),(0x7c6b94,65),(0x7c6310,80))
    for (a,n),h in zip(spans,hashes.split()):assert hashlib.sha256(read(a+d,n)).hexdigest()[:32]==h,hex(a+d)
    assert read(threshold,14)==bytes.fromhex('c7462000004843c7462400009643')
    assert u32(threshold-10)==system
    assert read(0x7c37af+d,6)==b'\xc7\x06'+struct.pack('<I',vt)
    assert [u32(vt+x) for x in (4,8,0x14)]==[a+d for a in (0x7c61f0,0x7c6300,0x7c6380)]
    for a in (0x7c3dee,0x7c3e0b,0x7c3e20):assert u32(u32(a+d+2))==0x3a83126f
    for a in (0x7c38fa,0x7c391a,0x7c3e68,0x7c3e9c):edge(a+d,convert)
    edge(0x7c4400+d,fraction);edge(0x7c6bb5+d,0x7c4700+d);edge(0x7c63fd+d,0x7c3cb0+d)
    print('PASS',hex(vt),'10 spans, thresholds, capacity/allocator/update slots, seven direct edges')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe');on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES):verify(data,p)
