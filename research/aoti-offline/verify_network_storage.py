"""Read-only native network-storage and SERVERSAVE receipts for supplied builds."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import hashlib
from pathlib import Path
import re
import struct
import sys
from zipfile import ZipFile
sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from verify_settings_native import mapped, OFF_SHA

ONLINE_SHA = '7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd'
OFF_SPANS = '''005cb752 14 20b2e822d2066299add96fa7dc82ba85d777b14ca1c307bb14385906f7a4a4df
004648c0 36 b8a7c47dac0a3c575a15faf2c2e1687dc17ebc7bc983d7f96b9731242778389b
004663bf 12 9c68e8fd81a374c65ea0cb924f615a203f6d0aa960f0dd9da0b29dbdb0722d6b
005db413 104 2927553817e07fee48270216b57734d9b9dec9f246d548678801627e10f9b36d
005d868f 123 c3fae748a273bf411111883c5b8434e492ad819dea04967c848bfa23fb11a8d9
0076cfa0 150 d5e45adcdfd29fd43fd3a8394ea4fa5fa68aa949b2dac0e24616f4e4b1634497
00775c10 296 cc54c3e2aeef12d69aee3abda25884d35ebcb942cfa36c429bfefd4a7b05e9a3
0076d150 82 f30a92ad32249e87b31dd26a6b0f4a4787a24a76ab944c93b0905ea75fd17a4c
00775da0 140 60b152dd441c00da16fc2478151cca6fad7235ccc19d68e52a75ed09554eda64
005d90d0 344 3f05bab0f32c49038cdcd0a3ad921a16c1362b1a59dde2ea4c124fd5b3985d5e
005d9230 281 4950bb743fb89042eb8badd755d6b759a697a5aa1b1aeb31d5d2f1424e1cc174
005d9050 63 cac78a9bfcd781e2dc868f5538e71542065e0fca3bfe38c633f5619e051ef26e
00506a70 116 10a5a944797f849bc30dc5eee70d52d1a7fbf9eb0cd2f1a5c02729bd35deb6da
00506be0 116 1a43528907aea1986b9041c3c16d498acbd1254a5135559f3d12995eddf61a62
00506c70 28 05c4c331621641f264b209d6c5c7364ba8deb52938767282578b4d51c6c6bc31
00506b00 28 ed91722987c1b87c4f06ece3a0aba53dacfe646883b62112ab9005097a8e64c2
007760b0 196 3ac34d983cb5f968903010e0938e23d1b303142a316de6a6bde0b666a462eef0
00776180 217 89a01144305c82d74e0d1c87be28128a71d5d33e404d16c93bfabc16d2e8500c
007762b0 31 9e4ea57ea6f87c3f872ba7a5ad6bd87e0457e8f0c0df9ee5e7a54ec018db0f33'''
ON_SPANS = '''00743f16 43 a245f2dcf0ffee843a8b3d254ff24df6c77736e054ed92f7452ebeec42450f87
00743b0f 23 5c09e63c8d6d60a38722d83603d5a69345c2b66d400fc13a5bbcfaf03b3a0a0a
005cc1f2 14 33d59e11f43300e644c4d926c753c91ce8fc7f4ed82f423bd457e7cca0a2cdb3
00476bfc 10 4c49a03ade15cdf47990d6f654dae36628704c660a31ac87a7d848bde678f972
005dbeb3 104 ce002295d1d615a1c356fc2970179b75f137dd1f3756da813881e39463f11f02
005d912f 123 314973170dccd80551281b4c7244e740606f4b25486918987cc21f0f9a0f8f53
00464fc0 7 f611fe54572f1ad8d3841f14a9385c4d4c6f8d71b9e8152120c775e59e5e2cbd
0046696f 7 f611fe54572f1ad8d3841f14a9385c4d4c6f8d71b9e8152120c775e59e5e2cbd'''
OFF_HITS = '4648c2 4663c1 475cb5 475d52 5d789e 5d78b9 5d82f4 5d8d0d 5d98eb 5d9903 5d9ff9 5da00d 5da56c 5dad91 5dada5 5dafb1 5db004 5db415 5dbb85 5dc74d 5dc93d 5dcdac 5dd428 5dd975'
ON_HITS = '464fc2 466971 475a75 475af2 5d833e 5d8359 5d8d94 5d97ad 5da38b 5da3a3 5daa99 5daaad 5db00c 5db831 5db845 5dba51 5dbaa4 5dbeb5 5dc625 5dd1ed 5dd3dd 5dd84c 5ddec8 5de415'


def verify(archive):
    with ZipFile(archive) as z:
        off, on, clementine = [z.read(n) for n in ('PsuIlluminusOff.exe', 'PsuIlluminus.exe', 'PsuIlluminus_Clementine.exe')]
    assert hashlib.sha256(off).hexdigest() == OFF_SHA
    assert hashlib.sha256(on).hexdigest() == ONLINE_SHA and on == clementine
    for image, spans, vtable, mode, runtime, hits in [
        (off, OFF_SPANS, 0x8c2f1c, 0xd5e9b5, 0x9a3af2, OFF_HITS),
        (on, ON_SPANS, 0x8abcd4, 0xb64bd5, 0x992f8a, ON_HITS),
    ]:
        read = mapped(image)
        for line in spans.splitlines():
            a,n,digest = line.split()
            assert hashlib.sha256(read(int(a,16),int(n))).hexdigest() == digest, a
        def u(a):
            return struct.unpack('<I',read(a,4))[0]
        col = u(vtable-4)
        assert read(col,12) == bytes(12)
        name = b'.?AVTMemoryCardNetworkStorageEvent@@\0'
        assert read(u(col+12)+8,len(name)) == name
        pe=struct.unpack_from('<I',image,60)[0]
        sec=pe+24+struct.unpack_from('<H',image,pe+20)[0]
        _,rva,n,raw=struct.unpack_from('<4I',image,sec+8)
        base=struct.unpack_from('<I',image,pe+24+28)[0]+rva
        def literals(value):
            return [base+m.start() for m in re.finditer(re.escape(struct.pack('<I',value)),image[raw:raw+n])]
        sites = literals(mode)
        assert sites == [int(s,16) for s in hits.split()]
        assert read(sites[0]-2,7)==read(sites[1]-2,7)==b'\xc6\x05'+struct.pack('<I',mode)+b'\0'
        for a in sites[2:]:
            assert read(a-1,1)==b'\xa0' or read(a-2,2) in (b'\x38\x1d',b'\x8a\x0d')
        assert not literals(runtime)
    game, online = mapped(off), mapped(on)
    for read, calls in [(game,[(0x5cb752,0x758530),(0x5db476,0x5d8610),(0x5d86f2,0x76cfa0),(0x5d8705,0x76d040),(0x76cfff,0x775c10),(0x76d17f,0x775da0),(0x76d195,0x75d0e0),(0x5d91f4,0x506be0),(0x5d9213,0x506a70),(0x5d9303,0x506b20),(0x5d930a,0x5069b0)]),(online,[(0x476c01,0x5cc000),(0x5cc1f2,0x7439f0),(0x5dbf16,0x5d90b0),(0x5d9192,0x751920),(0x5d91a5,0x7519b0)])]:
        for a,t in calls:
            op,rel=struct.unpack('<Bi',read(a,5))
            assert op==0xe8 and a+5+rel==t,hex(a)
    assert online(0x8410d0,11)==b'SERVERSAVE\0'
    assert online(0x743f37,5)==bytes.fromhex('a368f1a400')
    print('Network storage: 27 spans, 16 calls, 2 RTTI identities, 48 selector references, 2 runtime-field scans, online pair identity PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
