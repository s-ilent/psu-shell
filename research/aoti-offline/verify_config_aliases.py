"""Bounded native configuration call/operand census and motion-path receipts."""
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

# These groups describe reviewed direct call sites, not all indirect accesses.
GETTER_GROUPS = {
    'aspect': '4889b7 488d7a 488d9f 488dcb 488dff 4896b0 489817 4899fc 48a23a 48a25e 4a91b9 4ae972 4b380f 4b3852 4b39d4 4b572f 556f65 5645d2 5a4ae2 5c1ccb 5c1d11 5c9ba8 5d49f3 648eba 64c069 64c15f 64c23f 64c8b1 6a0351 6a134b 6a13a2 6a15f5 6a2763 6a5633 6aa0d7',
    'runtime_init': '5cb5e1 5cb5f1 5cb602 5cb616 5cb62b 5cb64d 5cb66f 5cb691 5cb6b3 5cb6d5 5cb6f7 5cb711 5cb733 5cb744 5cb752 5cb760 5cb771 5cb782 5cb7be',
    'lod': '4770a2 4770ad 4770b8',
    'logging': '469cc7 759d39',
    'window_mouse': '4779dc 4c3af1 550d2c 6c92c9 75e4e4 75e6ce 75f1e2',
    'screenshot': '550a20 550a5e',
    'keyboard': '4bb1c0',
    'shadow': '5d0201 5d04e0',
    'resolution': '5e6070 75f100',
    'account': '6cb898 6cb9b6',
    'path_copy': '75e5f0',
    'vsync': '75fd52',
    'audio': '760eec 76dfd4 76e76e 76ee6b 76effa 76fb1a 76fe1a 7705ad 776384',
    'gamepad': '778790 778813',
    'discarded_result': '564513',
}
TIMING = '472007 4775aa 4778af 477c30 4b4982 5e5de0 5ebf53 5ece5c 5ed08f 5f15d2 5feabd 64e39e 6ab6d0'
SPANS = '''005cb560 129 76410cdde91b79980a2ee0d5f10fefbbaddcff01e1d443381e5acae3391e121f
005cb6d5 139 3ffcbaa9e59cfdaf1726cfc6f0009d14c9ba2aee9127dd5a127b90478ef1e50c
0046d910 56 160cbff240ce8d2d04d175fb99b84a8f427b8d9768e22d1b7522f9d245a1c1b0
0049af50 32 f13f72853410b06c012a60426b51a732a3473d45321d8c1983493395c7264341
004f52b0 20 ef6740c8315842e10c946571bb2c81ca49806f2de9c01cc93081341d4be30c67
004f5700 188 ca6420b960fa6592ccce4a432b419eb0bf8c1767f02d2ad44168d353d0c883e0
004f5e60 70 5b897a4a55d377c20107ee636ed37bd20fb05acb82b02059958743b3535d8369
004f3f1c 56 9e89e64f26a70dfadb12d76012dd153bcae06558593dff1fbe308ef3d68c16aa
0049720f 62 25c8231805af73f6c362e8ffb14d90363b35f2ffaf8e0b7d0154a422f20b77eb
004f57c0 60 f66248f6e59ced4e8bd8008f78f214a68ce00c04952d57966c1210836162500b
004f6b0c 43 3577f19d6ec81de64f70bd137708c1926c94403bce59b29d278597f4dff1e538
0075f421 10 e7f59729ebd216a464fafbc7cbe999379e0aabf23d61bf63a1fbaa0b1b59634f
0075fa90 262 6ef63c6f1cfc9677c75fb0ca42ab7f53515a3458bbccd2b17477e110feab127e
00725f7b 39 8ef2eaefcbd22a7e5454a9d1b78624942074bd056cd6d271696cf6ab8990ef95
007309b7 57 9e024e60a53342036f576902bbdbfa3868c5d6a0bb7871368ade8616db526547
00732f70 394 7497fb6da8887917f86d09c8a83cdcccdfb8a5071c231e5409a842eccf6ef95b
007323a0 35 7f580e2a1397da37f7152dd81ebd8d39b719b8181cf903609462fd0effd316ba
007325e5 138 53b37a337f19ce70bdbfa9ad5a3ec80e72c32cfc500e2aaebcebe23641fdd029
0055571f 36 3313fa33ac4e0f14b9b86290449036334b427c545b9bf5ded8ac083622c6bb8f
00555cd0 104 24ba1fdd9a4ca6a57622ef88b2c43408e0b5ea8f82152e06c7bb9d68fa2de1bd'''
CALLS = [(0x476e11,0x5cb560),(0x49b30e,0x49af50),(0x4f6b21,0x4f52b0),
         (0x4f6b32,0x726020),(0x4f3f1e,0x4f5e60),(0x4f3f39,0x4f5700),
         (0x497211,0x4f5e60),(0x49722e,0x4f5700),(0x4f5759,0x726020),
         (0x4f5766,0x7331e0),(0x4f576e,0x7537b0),(0x4f57ae,0x730b50),
         (0x4f5788,0x726480),(0x4f57d6,0x726430),(0x4f57e6,0x733100),
         (0x733111,0x732f70),(0x73305d,0x732370),(0x73306e,0x7325c0),
         (0x75fb01,0x75fc10),(0x75fb6a,0x75fc10),(0x555736,0x753790),
         (0x555cf7,0x7537b0),(0x555d1b,0x733160),(0x555d2a,0x7331a0)]


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    pe = struct.unpack_from('<I',image,60)[0]
    sec = pe+24+struct.unpack_from('<H',image,pe+20)[0]
    assert image[sec:sec+8] == b'.text\0\0\0'
    _,rva,n,raw = struct.unpack_from('<4I',image,sec+8)
    base = struct.unpack_from('<I',image,pe+24+28)[0]+rva
    code = image[raw:raw+n]
    def literals(value):
        return [base+m.start() for m in re.finditer(re.escape(struct.pack('<I',value)),code)]
    def call(a,t):
        op,rel = struct.unpack('<Bi',read(a,5))
        assert op == 0xe8 and a+5+rel == t, hex(a)
    expected = [int(a,16) for sites in GETTER_GROUPS.values() for a in sites.split()]
    actual = [base+i for i in range(len(code)-4) if code[i]==0xe8 and
              base+i+5+struct.unpack_from('<i',code,i+1)[0]==0x758530]
    assert len(expected)==len(set(expected))==89 and actual==sorted(expected)
    assert literals(0x758530)==[]
    assert literals(0xa6aab8)==[0x75851b,0x758534,0x758809]
    timing = [int(a,16) for a in TIMING.split()]
    # The timing sites load EAX and pass it to the +0x10-only helper.
    for a in timing:
        assert read(a,5)==bytes.fromhex('b8ec3a9a00')
        sites = [i for i in range(a+5,a+16) if read(i,1)==b'\xe8' and
                 i+5+struct.unpack('<i',read(i+1,4))[0]==0x46d910]
        assert len(sites)==1,hex(a)
    assert literals(0x9a3aec)==sorted([a+1 for a in timing]+[0x476e0d,0x49b304,0x4f6b1d,0x5ccf77,0x6c9c61])
    for a in (0x9a3af2,0x9a3b10,0x9a3b18):
        assert not literals(a)
    for line in SPANS.splitlines():
        a,n,digest = line.split()
        assert hashlib.sha256(read(int(a,16),int(n))).hexdigest()==digest,a
    for a,t in CALLS:
        call(a,t)
    print('Config aliases: 89 direct getter candidates, 18 runtime base operands, 13 timing edges, 20 spans, 24 additional calls PASS')
    print('Getter groups:', ', '.join(f'{k}={len(v.split())}' for k,v in GETTER_GROUPS.items()))


if __name__ == '__main__':
    verify(sys.argv[1])
