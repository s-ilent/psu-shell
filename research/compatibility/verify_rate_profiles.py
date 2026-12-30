"""Read-only RATE consumer receipts for three pinned game images."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
 ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0x9a3af8,0x49af50,0x49b303,0x420770,0x5e8be1,54,0x4b0570,0x7c3cb0,0x7c63fd,0x49d980,(0x8ae04c,0x89e264,0x8ad758,0x8ad720,0x8ad880,0x8ad7d0),0x7eb44c,0x41fe10,0x993d60,'f13f72853410b06c012a60426b51a732 d2306ae7dda51018e093fe65999e89c5 868022cf19fd539fb0996de9796ef10d bd21ba5d3a6aa05928af59d1b5ea68dc 11757e1dcac09aca0527a2b27a8a20d7 ec5e47042679bc85130d74d3215c5c7b 1b2af2f9b8245d8675d19e68a8b0d191 ddddf40aa49a5ff4fe4f250511088f65 3e32fe665f37ff92c423f4a9d67f0e55 bde94c12bea834a7ee932e07320926d0 8d63b82e88f510f50d2f6b4c63ebe663 9fffdb3409f4fd5d702170d1dbf76e16 cc787f4410c8bf4999be32a47473248d'),
 ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',0x992f90,0x49aed0,0x49b283,0x420b00,0x5e9721,52,0x4b04e0,0x7a5470,0x7a7bbd,0x49d8f0,(0x896d84,0x886f9c,0x896490,0x896458,0x8965b8,0x896508),0x7ccd74,0x4201a0,0x9831f8,'b181066ac87c33c44000870cf686af78 5b7afb1bfd6cde8c123588c523ea256d cdb758f8a6bab987a1e11e391e430fc4 ee13cf8185be75b71d775a91275677fa 15566c854001c913d567ca86fb4d593f 72133800d696b50be143a07675cb651d 886503df59e1494f5f80c3a3829e4356 ddddf40aa49a5ff4fe4f250511088f65 64908fef60b034e53fb9d385d6ccd859 800e49de1d246d3104f63b052f3b2e44 4a02ba0ae818365e763f6dfa81610842 10d4936f9143ae3dadb5fa6edb7937c8 602ed58d1c26ec4e5a4e0ba69e03daae'),
 ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0x9caa60,0x49dee0,0x49e293,0x420c90,0x5fc881,52,0x4b3710,0x7d22d0,0x7d4a1d,0x4a09a0,(0x8c8b6c,0x8b8c04,0x8c8278,0x8c8240,0x8c83a0,0x8c82f0),0x7f9d44,0x420330,0x9bb6a0,'9ee382ee7aa2ab18ce772db2c7e32e96 0462498e42bfc58351a76e471637b146 7c5fcfb38fc9ab58231165d72c81aa29 e0f62ef781642806a37e1e5cc7c443ab 00ebad8bda1ffe5399b7ced4afe6b5e3 752d1baa1441eb858a0219bd42e77749 c479bdd931ad9cf80afd0cb7dde5544d ddddf40aa49a5ff4fe4f250511088f65 953c7c5ba79a243102fb620a14bcc07d 37dbbc4e33391056f3ed99a740d08976 4ad78f8d4d39f4d19a90e12cdf3a7707 658bde8e9c13bdcebd99b26e526298b3 25c936572c9a3847940af6dcd9f6c377'),
)
NAMES=('TYPDSystem','TObjLODModelPlayer','TDepthOfField','TBlur','TVolumeShadow','TLensflare')


def verify(data,p):
    sha,r,q,i,m,s,sn,pa,e,c,d,v,cv,mc,sc,hashes=p
    assert hashlib.sha256(data).hexdigest()==sha
    pe=struct.unpack_from('<I',data,60)[0]
    base=struct.unpack_from('<I',data,pe+52)[0]
    first=pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections=[struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    _,rva,size,raw=sections[0]; start=base+rva; code=data[raw:raw+size]
    def read(a,n):
        for _,rv,l,o in sections:
            if base+rv<=a and a+n<=base+rv+l:
                pos=o+a-base-rv;return data[pos:pos+n]
        raise ValueError(hex(a))
    def u32(a):return struct.unpack('<I',read(a,4))[0]
    def edge(a,t):assert read(a,1)==b'\xe8' and a+5+struct.unpack('<i',read(a+1,4))[0]==t,hex(a)
    def refs(a):return [start+x.start() for x in re.finditer(re.escape(struct.pack('<I',a)),code)]
    def calls(a):return [start+x.start() for x in re.finditer(b'\xe8',code) if x.start()+5<=len(code) and start+x.start()+5+struct.unpack_from('<i',code,x.start()+1)[0]==a]
    spans=((q,32),(i,0x9f),(m+0x37,0x8b),(m+0xcd,0xa3),(s,sn),(pa,58),(e+0x72,0x1b7),(e+0x72b,0x24),(d,0x41),(u32(v[3]+0x10),0x2f),(u32(v[3]+0x14),0x4e),(u32(v[4]+0x10),0x19),(u32(v[5]+0x10),0x77))
    for (a,n),h in zip(spans,hashes.split()):assert hashlib.sha256(read(a,n)).hexdigest()[:32]==h,hex(a)
    assert refs(r)==[m+0x99,i+0x11,pa+0x13,s+1]
    assert u32(i+1)==r-12
    for a in (q,pa):
        offsets=(13,20,27) if a==q else (33,42,51)
        assert [u32(u32(a+o)) for o in offsets]==[0x3f800000,0x3f28f5c3,0x3ea8f5c3]
    for vt,name in zip(v,NAMES):
        expected=('.?AV'+name+'@@\0').encode()
        assert read(u32(u32(vt-4)+12)+8,len(expected))==expected
    assert u32(v[0]+0xc0)==pa and u32(v[2]+0x10)==d
    assert read(m+0x3d,6)==b'\xc7\x06'+struct.pack('<I',v[1])
    assert u32(sc)==s-0x31
    assert calls(q)==[i+0xb] and calls(m)==[mc] and calls(e)==[c]
    edge(d+0x30,cv);edge(e+0x1b8,cv)
    assert read(e+0x12c,10)==bytes.fromhex('ff92c0000000d95c2430')
    print('PASS',hex(r),'13 spans, four RATE operands, six RTTI types, scalar constants and call receipts')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe');on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES):verify(data,p)
