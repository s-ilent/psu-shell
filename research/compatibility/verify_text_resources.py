"""Pinned text archive/member dispatch, relocated string lookup and override table."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0x96aa80,0x9a09a0,0x556680,0x7154a0,768,0x755f30),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',0x959f08,0x98fe38,0x557160,0x711820,771,0x742fc0),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0x991f68,0x9c7758,0x5630f0,0x73f150,816,0x770af0),
)
STEMS = 'BossText DungeonLobbyText EnemyText ItemAbilityText ItemCostumeText ItemGeneralText ItemShieldText ItemWeapon01GRM_Text ItemWeapon02CON_Text ItemWeapon03TNR_Text MemoryCard ObjectText PlayerText QuestText WindowText WItemWeapon04KBR_Text'.split()
HASHES = (
    '2577dbd16665a852292dc8e881ef99238796bbae7068e722e11633d98a1ec36b ca63d7b729758dc696b2aa4b720fb66d83bbd467bd2abf7e74abba2bf7393c91 c435d6f553c5247a4f6a47832ea39f8fc216803bf5dcb4e93f5a8471947d54ba 9b659dba1de22ca25d4c8cdf25f0b897eff9b41032cc9071e04260163fdb9646 1d3a8ab9c8b998f5cc5f693663358b17cbf9d910c0b6e1bbbce4fb767a2b7d83 5aca6ffe5b774b92faabe81cdcb2db03bdd3615ba7663d2554b8174a18d6cf00',
    'dd1d0a47a7969284b0605cee02ee0152d3d1d8dd87cd6f0e0dddd1305b255aac 4774f68044b69daeb6fc5beb3fd35b81c6d1f9e0bfb7b4c7c93189f95919d6c6 ff4bea3395552ce96f5ba9b4e6050243b69875e0c337e5ed54a45c784239b76c b83c676c067841c3ed6ad5fd6dc9b7f5445346335da6070628a68d8c1802ea80 7b8fc5cbc7d009efd9e086d4c548df825f35b2d35fcba451015b47aef6362ced 6c4e4126dd3bf136f0460b8a752f87e4f61e3904107263ce6e8c8eedfedfd810',
    '283837a5a89b290b4495350b5c3f48ece88c29ba4a2a92c82ee6e571e55ba22c d19cb4eac306d472cce547026729e4e1ecaf35c47dcb5f854423fd3984fa400c 17f20720dcf40cb54d6a39bd401925668fa7948feabe8f5191311deb22554a75 cfebbc0ed3dce3cafcd9dc5a8bc95c71f59f31814681d569179ad628275ff1ab 5fb9444fdbc12a6853542e6248ae86d928dd74b4c40be2388207e0580a61ce6d c05fb0f62725ddb1d7c9c09227726bb23fb620736639dc8b6a57c275fe8cf01e',
)


def verify(data,i):
    sha,archive,member,p,l,ncalls,resolver=PROFILES[i]
    assert hashlib.sha256(data).hexdigest()==sha
    pe=struct.unpack_from('<I',data,60)[0]
    base=struct.unpack_from('<I',data,pe+52)[0]
    first=pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections=[struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    _,rva,size,raw=sections[0];start=base+rva;code=data[raw:raw+size]
    def read(a,n):
        for _,v,leng,off in sections:
            if base+v<=a and a+n<=base+v+leng:
                pos=off+a-base-v;return data[pos:pos+n]
        raise ValueError(hex(a))
    def u32(a):return struct.unpack('<I',read(a,4))[0]
    def name(a):return read(u32(a),48).split(b'\0')[0].decode('ascii')
    def span(a,n,h):assert hashlib.sha256(read(a,n)).hexdigest()==h,hex(a)
    def edge(a,t):assert read(a,1)==b'\xe8' and a+5+struct.unpack('<i',read(a+1,4))[0]==t
    def calls(t):return [start+m.start() for m in re.finditer(b'\xe8',code) if m.start()+5<=len(code) and start+m.start()+5+struct.unpack_from('<i',code,m.start()+1)[0]==t]
    langs='J AE BE F G S I K CS CT'.split()
    assert [name(archive+j*4) for j in range(10)]==['ga_Text_'+s+('_up3' if i==2 and j==0 else '')+'.nbl' for j,s in enumerate(langs)]
    for j,s in enumerate(('J','AE','F','G','CT')):
        stems=STEMS if j<4 else [x for x in STEMS if x!='DungeonLobbyText']
        assert [name(member+j*64+k*4) for k in range(len(stems))]==[x+'_'+s+'.bin' for x in stems]
    span(l,410,'aa27eba34a7e24a1d5c3cbadb8b67bf218f9dc7377194dd56ae9cf35e1a0cbaa')
    for (a,n),h in zip(((p-0x210,68),(p-0x1b0,184),(p-0xf0,192),(p+0x46,82),(p+0x126,82),(p-(0x270 if i==2 else 0x2d0),82)),HASHES[i].split()):span(a,n,h)
    assert tuple(u32(p-0x58+j*4)-p for j in range(10))==(-0xd0,-0xb8,-0x5a,-0xa0,-0x88,-0x5a,-0x5a,-0x5a,-0x5a,-0x70)
    for off in (0,0xe0):
        assert tuple(u32(p+off+0xb8+j*4)-p-off for j in range(10))==(0x66,0x6d,0x9d,0x7a,0x81,0x9d,0x9d,0x9d,0x9d,0x8e)
        assert name(u32(p+off+0x8f))=='QuestText_CT.bin'
        edge(p+off+0x98,resolver);edge(p+off+0xa2,l)
    assert len(calls(l))==ncalls and len(calls(l+0x170))==7
    print(f'Profile {i}: 10 archives, 79 members, lookup/relocation, override, CT mismatch and {ncalls} direct lookup candidates PASS')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe');on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for i,data in enumerate((off,on,Path(sys.argv[2]).read_bytes())):verify(data,i)
