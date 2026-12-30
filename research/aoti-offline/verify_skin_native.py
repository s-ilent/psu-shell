"""Verify the pinned AOTI palette-to-indexed-texture research anchors."""
import argparse, hashlib, struct
from pathlib import Path
SPANS={
0x5427aa:'a3a4ded500',0x5442ff:'89451c',0x544366:'8b6d1cbb3ca78800',0x5443fa:'897500',0x54445a:'83c504',0x544941:'8b531c8b3417',0x544988:'896b1c',
0x53ff8a:'8b461c',0x53ff93:'8b08',0x53ffb1:'8b480c',0x53ffce:'8b9d5c010000f7c30000ff7f74048bca',0x53fffa:'6a40',0x540007:'6880000000',0x54005b:'8b89dc000000',0x540070:'8b92e0000000',0x540085:'8bb8e4000000',0x5400b7:'6a20',0x5400c4:'68a0000000',
0x5cc8dc:'8d2cca568b7514',0x5cc908:'8b5d008b420480e301f6db1bdb83e3fc',0x5cc946:'0fb60a8b0c8f890e',0x5cc997:'0fb60b8bf1c1e9048b0c8f83e60f890a8b0cb783c204890a',0x5ccc30:'0fb6020faf4424140101',0x5ccc6a:'8b43040faf44241803c1',0x5ccc82:'8b0fc1f9088808',0x5cc6ef:'f704c100000002',0x5cc722:'8b432085c0',0x5cc737:'ff514c',0x5cc763:'8d4fc08b7c24108bc1c1e902f3a5',0x5cc786:'ff5150',0x543638:'ff24855c375400'}
CALLS={0x542799:0x544100,0x542801:0x544640,0x542ad9:0x543620,0x542d75:0x543620,0x54367f:0x53ff20,0x53ff59:0x53ff60,0x540030:0x5ccbb0,0x5400e5:0x5ccbb0,0x541717:0x5cc630,0x542b3e:0x5cc630,0x542c1a:0x5cc630,0x542ca3:0x5cc630,0x5cc684:0x5cc6e0,0x5cc6fc:0x5cc8d0,0x5cc67b:0x5ccb00,0x5cc6c2:0x5ccb00}
def verify(path):
    b=Path(path).read_bytes();assert hashlib.sha256(b).hexdigest()=='97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
    p=struct.unpack_from('<I',b,0x3c)[0];n=struct.unpack_from('<H',b,p+6)[0];opt=struct.unpack_from('<H',b,p+20)[0];base=struct.unpack_from('<I',b,p+24+28)[0]
    sections=[struct.unpack_from('<4I',b,p+24+opt+i*40+8) for i in range(n)]
    def read(a,n):
        r=a-base
        for _,v,l,o in sections:
            if v<=r and r+n<=v+l:return b[o+r-v:o+r-v+n]
        raise ValueError(hex(a))
    for a,h in SPANS.items():assert read(a,len(h)//2)==bytes.fromhex(h),hex(a)
    for a,t in CALLS.items():
        op,rel=struct.unpack('<Bi',read(a,5));assert op==0xe8 and a+5+rel==t,hex(a)
    groups=[]
    for i in range(12):
        ptr,count,start,length=struct.unpack('<4I',read(0x88a738+16*i,16));ids=struct.unpack('<'+'I'*count,read(ptr,count*4));groups.append((ids,start,length))
    flat=[v for ids,_,_ in groups for v in ids]
    assert len(flat)==78 and sorted(flat)==list(range(78))
    assert flat[:6]==[75,76,77,72,73,74] and flat[55:58]==[69,70,71]
    assert groups[0][1:]==(128,64) and groups[8][1:]==(160,32)
    assert struct.unpack('<I',read(0x54375c+3*4,4))[0]==0x54367f
    print(f'{len(SPANS)} native instruction spans, {len(CALLS)} call edges, 78 flattened palette IDs and stage 3 dispatch PASS')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);verify(p.parse_args().exe)
