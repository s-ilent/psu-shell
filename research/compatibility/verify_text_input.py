"""Read-only ANSI/IME text input receipts for three distinct game images."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', 0x853000, 0x7c2d60, 0x4c4f70, 0x4c5250, 0x4c46d0, 0x4c4a30, 0x4bfdb0, 0x4bfd60, 0xd51528, 0x4c588d, 0x4c3b97, 0x4c51da, 0x4c3ba8, 0x4c3cd5, 0x4c3d20),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', 0x83f000, 0x7a4510, 0x4c4d20, 0x4c5020, 0x4c4480, 0x4c47e0, 0x4bfc70, 0x4bfc20, 0xb56ab8, 0x4c565d, 0x4c3a47, 0x4c4fa1, 0x4c3a58, 0x4c3b85, 0x4c3bd0),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda', 0x86d000, 0x7d1350, 0x4c9070, 0x4c9370, 0x4c87d0, 0x4c8b30, 0x4c4070, 0x4c4020, 0xb8f0d8, 0x4c9995, 0x4c7d97, 0x4c92f1, 0x4c7da8, 0x4c7ed5, 0x4c7f20),
)
SPANS = (
    '''4c3b83 43 90182b9a198eb33bade9eba5395e688f
4c3cc0 95 f96abeb0b9bc87cc6281578d6cd17bb71
4c4f70 623 3f8df7dd4418e426888b6549ee54311ed
4c5250 155 6c327312cfee2af6edacff4381665e641
4c46d0 832 b62d128a61f0c8dfe011f9d5f497e3dec
4c4a30 672 0a3d7b27bebd0d47ab367eea5e18c9cdd
4c588d 79 7f352f7935f81542896b6bc8efa65ff17
4bfdb0 70 ca7a9b816d5c2794c1beb9aa417b4bf8
4c3d20 196 fe56197adb408a777960bf555467b806''',
    '''4c3a33 43 7948bdf9ff851a99afdd83b117b22ac6
4c3b70 95 e68fa083f75a0395ff8b91005f33571a
4c4d20 646 c4ec9e858a5e8d7c938e054d6892608a
4c5020 155 a7df3b1cb8f904e17282259dfcb75a60
4c4480 832 eea6093962f43593de1772aefd1cc5bc
4c47e0 672 9bd8442aaffcc9472f944bf39e62eac87
4c565d 79 31e385c0bad52a47e5fb97600abecdfd
4bfc70 70 ca7a9b816d5c2794c1beb9aa417b4bf8
4c3bd0 196 3a85fbe87414bd2df6519a0a816dc9fd''',
    '''4c7d83 43 1256bf48748d6e70110c2edb952377be
4c7ec0 95 361a5815528867b59fb6805fca9b6130
4c9070 646 b996934ad00608612388170e926092eb
4c9370 155 fb00a795aec4c0d2851f2ee48b26c3ef
4c87d0 832 0e9a961663f57aba3ada0f9cecabc7b9e
4c8b30 672 f6f096d68435b53bb11d85fd46680255
4c9995 79 03d0937fb985d2c882bc6f777451e08e
4c4070 70 ca7a9b816d5c2794c1beb9aa417b4bf8
4c7f20 196 a838d063a1639317095674f284af198c''',
)


def verify(data, i):
    sha, iat, thunk, wnd, char, comp, cand, append, copy, buf, consume, install, forward, setproc, restore, place = PROFILES[i]
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I', data, 60)[0]
    base = struct.unpack_from('<I', data, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<4I', data, first+40*j+8) for j in range(struct.unpack_from('<H', data, pe+6)[0])]
    _, rva, size, raw = sections[0]
    code = data[raw:raw+size]
    def read(a, n):
        for _, v, length, off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos = off+a-base-v
                return data[pos:pos+n]
        raise ValueError(hex(a))
    def u32(a):
        return struct.unpack('<I', read(a, 4))[0]
    def literals(a):
        return [base+rva+m.start() for m in re.finditer(re.escape(struct.pack('<I', a)), code)]
    def edge(a,t):
        op, rel = struct.unpack('<Bi', read(a,5))
        assert op == 0xe8 and a+5+rel == t, hex(a)
    for line in SPANS[i].splitlines():
        a,n,h = line.split()
        assert hashlib.sha256(read(int(a,16),int(n))).hexdigest().startswith(h), a
    imports = {}
    desc = base+struct.unpack_from('<I',data,pe+128)[0]
    while True:
        lookup,_,_,dll,t = struct.unpack('<5I',read(desc,20))
        if not dll: break
        j=0
        while True:
            v=u32(base+(lookup or t)+4*j)
            if not v: break
            if not v>>31: imports[base+t+4*j]=read(base+v+2,80).split(b'\0')[0]
            j+=1
        desc+=20
    for off,name,t in ((0x80,b'ImmGetContext',0),(0x8c,b'ImmReleaseContext',18),(0xa8,b'ImmGetCompositionStringW',66),(0xac,b'ImmGetCandidateListW',72),(0x98,b'ImmSetCompositionWindow',36),(0x78,b'ImmSetCandidateWindow',42)):
        assert imports[iat+off]==name
        assert read(thunk+t,6)==b'\xff\x25'+struct.pack('<I',iat+off)
    for a,name,off in ((forward,b'CallWindowProcA',0x390 if i==0 else 0x38c),(setproc,b'SetWindowLongA',0x398 if i==0 else 0x394),(restore,b'SetWindowLongA',0x398 if i==0 else 0x394)):
        assert imports[iat+off]==name
        assert read(a,6)==b'\xff\x15'+struct.pack('<I',iat+off)
    assert literals(wnd)==[install] and read(install-1,1)==b'\x68'
    edge(wnd+0xef,char)
    edge(wnd+0x101,comp)
    edge(char+0x88,append)
    edge(comp+0x96,thunk+66)
    edge(comp+0xd2,append)
    edge(cand+0x67,thunk+72)
    edge(cand+0x8e,thunk+72)
    edge(consume+0x17,copy)
    assert read(consume,9)==bytes.fromhex('8d4e24b800020000ba')
    assert u32(consume+9)==buf
    assert len(literals(buf))==5
    print(f'Profile {i}: 9 spans, IME/ANSI imports, 8 call edges, subclass and buffer census PASS')


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe')
        on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for i,data in enumerate((off,on,Path(sys.argv[2]).read_bytes())):
        verify(data,i)
