"""Read-only YPD parser, emitter factory and render-class receipts."""
import hashlib,struct,sys
from pathlib import Path
from zipfile import ZipFile
P=(
('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0,0,0x8ae04c,0x4a6061),
('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',-0x1e840,-0x1e840,0x896d84,0x4a5fc5),
('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0xe690,0xe620,0x8c8b6c,0x4a9145),)
# SHA-256 prefixes generated from exact pinned executable spans.
H=(
'd88f4892475be28a29ec3288967bcf6c ef0479062e7101d4402e1ea4ef8e7f05 08b98f68812cc4594e86b762c1f50aa0 f429023b3af9998b67421f40c73709cf bf7708f6481f32a7d0bb9b375ed14133 8be1da7df6ad731f913b37277a4863b7 3ca5256a2c100bcd82daeb0b7c900f59 8cbfd6939fe38fb4a2efa17badf0bb2b df24caa7d289117c263249ab9510ad23',
'a28a368a22cc9229f4e2899d70038f1c 56842df4b40d93cd966f12fed31f3a02 92059ba1904bd6fdf8a7e868b0d883de adac4cf14477a6683d74067cff9ddb5b d75beae94be193a6f31c26007b6c05e4 655fc44cbeb16a0fa80efa07cff0d846 b426ba12b597a1d2b01521fc8ef8f4bc 798ae6b2b6aeff912894fd2574fa9d0b 3725bbad57671749b31bdf56e12a3eb0',
'3fca1f68bc7f2412e58c6fcef5c0def7 b900532f0d0700e2d0e4b958b8a3f513 902671c01de995e6405d36d79bc48584 4640f10eea64f5aa27cd4bbca418e863 5bf8797d10dccef5610e7640275b2a4c f7be47e835080dfb2440614d17831f63 d4c37c14279248af31269f9bfc3f9b65 2367777bf6799de7d26711919e9eabd5 a49e971ea63c866456fa52a4b1136ff2',)
def verify(data,p,expected):
 sha,d,c,v,caller=p
 assert hashlib.sha256(data).hexdigest()==sha
 pe=struct.unpack_from('<I',data,60)[0];base=struct.unpack_from('<I',data,pe+52)[0]
 first=pe+24+struct.unpack_from('<H',data,pe+20)[0]
 sections=[struct.unpack_from('<4I',data,first+40*i+8) for i in range(struct.unpack_from('<H',data,pe+6)[0])]
 def read(a,n):
  for _,r,l,o in sections:
   if base+r<=a and a+n<=base+r+l:
    pos=o+a-base-r;return data[pos:pos+n]
  raise ValueError(hex(a))
 def u(a):return struct.unpack('<I',read(a,4))[0]
 def dest(a):
  assert read(a,1)==b'\xe8';return a+5+struct.unpack('<i',read(a+1,4))[0]
 a=0x7cb130+d;b=0x7caa50+d;e=0x7c3770+c;h=u(v+0x70)
 assert read(u(a+0x36),4)==b'YPD0'
 assert dest(caller)==a and dest(a+0x18d)==b and dest(b+0xb4)==e
 assert dest(a+0xff)==a-0x7e0
 assert struct.unpack('<4I',read(u(e+0x10c),16))==(11,4,12,13)
 factory_hashes={0: "64a8496a7c293b06065929be43767f48", -0x1e840: "f48dc96075a5f013c85080a0167d4f5c", 0xe690: "5e0e0027fec8ad403f5503820a633a19"}
 assert hashlib.sha256(read(a-0x7e0,0xef)).hexdigest()[:32]==factory_hashes[d]
 assert struct.unpack('<15i',read(u(e+0x95),60))==(-1,0,0,0,1,2,2,2,2,3,3,4,5,-1,3)
 assert struct.unpack('<4I',read(u(b+0x4d),16))==tuple(b+x for x in (0x124,0x51,0x8c,0xcd))
 assert struct.unpack('<8I',read(u(h+0x26),32))==tuple(h+x for x in (0x2a,0x2a,0x69,0x69,0xa8,0xa8,0xe3,0xe3))
 spans=[(a,0x1d9),(b,0x190),(e+0x4e,0x139),(e+0x28f,0x194),(h,0x132)]
 for off,name,pattern in zip((0x52,0x91,0xcc,0x107),('2DPC','2DPCT','3DPC','3DPCT'),('8d0c7fc1e102','8d0cbfc1e102','c1e704','8d0c7fc1e103')):
  t=dest(h+off);body=read(t,108);i=body.index(b'\xc7\x06');vt=u(t+i+2)
  name=('.?AVTYPDDrawPrimitive'+name+'@@\0').encode()
  assert read(u(u(vt-4)+12)+8,len(name))==name
  assert bytes.fromhex(pattern) in body
  spans.append((t,108))
 hashes=' '.join(hashlib.sha256(read(x,n)).hexdigest()[:32] for x,n in spans)
 assert hashes==expected
 print('PASS',hex(a),hex(b),hex(h),'10 spans, versioned header, dispatch tables, RTTI, strides')
if __name__=='__main__':
 with ZipFile(sys.argv[1]) as z:
  off=z.read('PsuIlluminusOff.exe');on=z.read('PsuIlluminus.exe');assert on==z.read('PsuIlluminus_Clementine.exe')
 for i,(data,p) in enumerate(zip((off,on,Path(sys.argv[2]).read_bytes()),P)):verify(data,p,H[i])
