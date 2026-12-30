"""Pinned native dialogue playback control/state receipts; no game execution."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

# hash, parser, state step, RTTI vtable, parser call, default table, rate global,
# constructor span hash, parser span hash, step span hash, four audio callees,
# length classifier, multiplier write branch, PSUC flag.
PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0x5fc3e0,0x5fc5b0,0x8c60d4,0x5fc6fd,0x96e670,0x9a3830,'401ac3728b13f18b5df3f56d891e46caf212b6e8d20053fb9f274cb0a8059014','ea0d163953be2b7c433b6716543d82c5d4d2852eaf8f967eab6d60f92cc33edb','c3fa52903cd8daa796e706c889baba822005658136e10dde16e16bfdf3fad411',(0x5197a0,0x52a970,0x5ce830,0x5cd3b0),0x4b9360,0x6c96b2,False),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',0x5fd090,0x5fd260,0x8aeedc,0x5fd3ad,0x95db28,0x992cc8,'79fe1e0388c3001253c7cb0da5de156f94a2c1e5a10cce77f5c32bb365229038','915e83425b751ab8e79b29ecb17483d95bea060e4e62614fcde970c951a2e8ba','7cdd6418315585cc28080dc01e25d6741f8f3a105dfdb5f65a350bef5827b172',(0x519980,0x52adc0,0x5cf330,0x5cde60),0x4b91c0,0x6ca732,False),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0x611a10,0x611be0,0x8e2b34,0x611d4b,0x995eec,0x9ca780,'fde0b7a92b9bd292a8bc175b24127d1e1af320afc8160d06cbc9c805b1e61c24','6586adf64ec32ba04f1d31afb7979172769fee0f6886645d1ea5fd32c04dc870','36182952d15c82c5e1adb289a30aac2d543d150caed83cd9d62a025701a89af3',(0x524b10,0x5363f0,0x5e1590,0x5e00a0),0x4bc610,0x6f3e12,True),
)

def verify(data,profile):
    sha,a,s,vt,site,defaults,rate,ch,ph,sh,targets,length,writer,psuc=profile
    assert hashlib.sha256(data).hexdigest()==sha
    pe=struct.unpack_from('<I',data,60)[0]
    assert data[pe:pe+4]==b'PE\0\0'
    base=struct.unpack_from('<I',data,pe+52)[0]
    first=pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections=[struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    _,rva,size,raw=sections[0]; start=base+rva; code=data[raw:raw+size]
    def read(addr,n):
        for _,v,l,o in sections:
            if base+v<=addr and addr+n<=base+v+l:
                pos=o+addr-base-v
                return data[pos:pos+n]
        raise ValueError(hex(addr))
    def u32(addr): return struct.unpack('<I',read(addr,4))[0]
    def span(addr,n,h): assert hashlib.sha256(read(addr,n)).hexdigest()==h,hex(addr)
    def edge(addr,target):
        op,rel=struct.unpack('<Bi',read(addr,5)); assert op==0xe8 and addr+5+rel==target,hex(addr)
    def calls(target):
        return [start+m.start() for m in re.finditer(b'\xe8',code) if m.start()+5<=len(code) and start+m.start()+5+struct.unpack_from('<i',code,m.start()+1)[0]==target]
    span(a-0x223,0x52,ch); span(a,0x136,ph); span(s,0x1d8 if psuc else 0x1bc,sh)
    span(a-0x80,0x79,'cd9cdb7074e5e6b0c671a9b80587fea7895ad53e8575b8eafca2590af7afaaa1')
    assert read(u32(u32(vt-4)+12)+8,len(b'.?AVTWindowCustomPut@@\0'))==b'.?AVTWindowCustomPut@@\0'
    assert u32(vt+4)==a-0x80
    assert struct.unpack('<2I',read(defaults,8))==(1,2)
    assert read(a-0x1e5,17)==b'\xf7\x3d'+struct.pack('<I',rate)+b'\x0f\xaf\x05'+struct.pack('<I',defaults+4)+b'\x89\x45\x50\x38'
    for off,value in ((0,2),(15,0)):
        assert read(writer+off,10)==b'\xc7\x05'+struct.pack('<II',defaults+4,value)
    expected=bytearray([4]*122)
    for k,v in ((0xf817,0),(0xf818,1),(0xf880,2),(0xf890,3)): expected[k-0xf817]=v
    assert read(a+0x14c,122)==expected
    assert tuple(x-a for x, in struct.iter_unpack('<I',read(a+0x138,20)))==(0xc0,0xd1,0xe9,0x108,0x12a)
    expected_state=(0x21,0x15e,0x51,0xcd,0x7c,0xda,0x110,0x1ce,0x130,0x1b5) if psuc else (0x21,0x13f,0x51,0xb7,0x71,0xc4,0xfa,0x1b3,0x11a,0x19a)
    assert tuple(x-s for x, in struct.iter_unpack('<I',read(s+(0x1d8 if psuc else 0x1bc),40)))==expected_state
    assert calls(a)==[site] and calls(s)==[a-0x4b,a-0x20]
    for off,t in zip((0xf1,0xfe,0x111,0x118,0x12a),(*targets,length)): edge(a+off,t)
    if psuc:
        for off in (0x6b,0xbc,0x151): assert read(s+off,3)==bytes.fromhex('385e71')
    if not psuc and a==0x5fc3e0:
        for addr,n,h in ((0x52a970,88,'70fb947a373ae691138c1678173ba05ac986ca48e871f193cec201777463ee26'),(0x52a800,116,'cfd34c6f5c2c4deb05b4db036d4a5d58e4e32128a97b257da9b5bdbf28d0c63d'),(0x5cd3b0,213,'d4e30e7a80d4fea397f74e5b1cab18a6bd56bb24d16c16e691416adef64f5b25'),(0x754040,77,'331e960d9edf27f46223790dc4a27a4611cf3624e8186f5e67f7a1c6ec5d05a9'),(0x76eb00,128,'85464014102cd46d7cb6f3c6ae31c0d5202c2bf1c99d0eb12ddcc9a6434c7338'),(0x5ce830,96,'362454d4415bbd6dc90f1fedd07e230fd9200681776b92d94437addd3356e920')): span(addr,n,h)
        for addr,t in ((0x52a9c0,0x52a800),(0x52a841,0x754250),(0x52a867,0x612620),(0x5cd401,0x754040),(0x754086,0x76eb00)): edge(addr,t)
    print(f'PASS {a:08X}: dialogue class, control and state tables, rate multiplier, audio edges')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe'); on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES): verify(data,p)
