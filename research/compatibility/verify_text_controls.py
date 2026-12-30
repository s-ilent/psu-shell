"""Pinned formatting state and native text-control dispatch; no execution."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', 0, 0x4c35c0, 0xd513a8, 43, (0x556650,0x556680,0x556760), '19d7a529ceab61a8c84c2c362c44d6ba57d02c2be1ddb38380bbf3d1190a05f4', '4e621185a1675f5e4f6e3f891b4197bebd2f307f54bab96232d97b87ab90e4e6', '4ca37d05697e0e4e614418befd820fa52fa8ec49c13a6077e91a3ca7be55c721'),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', -0x1a0, 0x4c3470, 0xb56938, 41, (0x557130,0x557160,0x557240), 'da6d3f954fc13fc2e2661cb5a6262291976a09b603c795278eda1172db970017', 'b69e64b3b2a06419f5896defe2a225f7ea7d27e99f7c8773e1ee27a6f872918b', 'efeb593e447ba48be554fa689bd8aead53d2c58862ff6b949b04aabb4d14c16f'),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda', 0x32b0, 0x4c77c0, 0xb8ef58, 43, (0x5630c0,0x5630f0,0x5631d0), 'b6527a93310057f06788d7d350be9a75377533f4cd8320341382a08511ee00d2', '4007a62ff976a1aeb52be6701761680b55a0e39616a2b23ebbb06c91aaed087f', 'ae66da1fa45ebce4da1f8cd2ed874d46012911bc9abb69fb68271039d746fcdf'),
)
PALETTE = ((0x9702,0xffffffbe),(0x975d,0xff0000ff),(0x9780,0x00f000be),(0x9779,0x0000ffff),(0x9772,0x969696ff),(0x9787,0xffff00ff),(0x97ae,0xd76400ff),(0x97b5,0xffcdb4ff),(0x97bc,0x8049eeff),(0x97c3,0xbc49bcff),(0x97a7,0x000000ff))

def verify(data, profile):
    sha, d, fmt, default, count, providers, *hashes = profile
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I',data,60)[0]
    base = struct.unpack_from('<I',data,pe+52)[0]
    first = pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections = [struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    _,rva,size,raw = sections[0]
    start,code = base+rva,data[raw:raw+size]
    def read(a,n):
        for _,v,length,off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos=off+a-base-v
                return data[pos:pos+n]
        raise ValueError(hex(a))
    def u32(a): return struct.unpack('<I',read(a,4))[0]
    def span(a,n,h): assert hashlib.sha256(read(a,n)).hexdigest()==h,hex(a)
    def edge(a,t):
        op,rel=struct.unpack('<Bi',read(a,5))
        assert op==0xe8 and a+5+rel==t
    def calls(t):
        return [start+m.start() for m in re.finditer(b'\xe8',code) if m.start()+5<=len(code) and start+m.start()+5+struct.unpack_from('<i',code,m.start()+1)[0]==t]
    def jump(a,n): return tuple(x-d for x, in struct.iter_unpack('<I',read(a+d,n*4)))
    for a,n,h in zip((0x4b9360,0x4b94a0,0x4b96f0),(320,581,288),hashes): span(a+d,n,h)
    for offset,value in PALETTE:
        assert read(0x4b0000+offset+d-1,5)==b'\xb8'+struct.pack('<I',value)
    assert jump(0x4b97e0,12)==(0x4b97ad,0x4b97b4,0x4b97bb,0x4b97c2,0x4b97c7,0x4b97c7,0x4b97c7,0x4b97c7,0x4b97c7,0x4b97a6,0x4b97c7,0x4b979f)
    assert u32(0x4b97a0+d)==default and read(0x4b97c7+d,22)==bytes.fromhex('8b4e1081e1ff00000083f92077052500ffffff894610')
    assert read(fmt+0x59,10)==bytes.fromhex('c644241100c644241201')
    assert read(fmt+0x129,31)==bytes.fromhex('81ea15f800000f84270200004a0f84190200008a54241284d20f84fe010000')
    assert read(fmt+0x346,0x5f)==bytes.fromhex('c644241201c744242c19000000eb13c644241201eb05c6442412008be9c6442411018b44242c4083f8198944242c0f8236fdffff8a44241184c0751b8b442414668b0c6b8b54244866890c42454089442414c64424120166833c6b00c74424')
    assert jump(0x4b93ec,4)==(0x4b938b,0x4b93c1,0x4b93c1,0x4b938b)
    assert jump(0x4b93fc,2)==(0x4b93e5,0x4b93c7)
    assert read(0x4b9404+d,19)==bytes.fromhex('00000000000000000000000000000100010000')
    assert jump(0x4b9418,3)==(0x4b93e5,0x4b93c1,0x4b93c7)
    assert jump(0x4b9630,6)==(0x4b953a,0x4b9600,0x4b9547,0x4b954d,0x4b9600,0x4b9600)
    assert jump(0x4b9648,10)==(0x4b9572,0x4b957a,0x4b9582,0x4b958a,0x4b9592,0x4b95aa,0x4b95c3,0x4b9600,0x4b95dc,0x4b95e4)
    span(0x4b9670+d,117,'6ed74ccb085f72fd2635ce0a6df2682ee90fdeca789490df2c2841ade90edbe6')
    for a,t in zip((0x4b9598,0x4b95b1,0x4b95ca),providers): edge(a+d,t)
    assert len(calls(0x4b9360+d))==count and len(calls(0x4b94a0+d))==6 and calls(0x4b96f0+d)==[0x4b94fa+d,0x4b953a+d]
    print('PASS',hex(0x4b94a0+d),'11 palette constants, control dispatch, parser escape branches, three dynamic-provider edges and call census')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe')
        on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES): verify(data,p)
