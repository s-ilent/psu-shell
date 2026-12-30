"""Verify source call-site inventory against a local offline executable."""
from source_view import source
from profile_reader import hex_array
import struct, sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
pe=struct.unpack_from('<I',b,0x3c)[0]
assert b[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',b,pe+4)[0]==0x14c
assert struct.unpack_from('<I',b,pe+52)[0]==0x400000
assert struct.unpack_from('<I',b,pe+80)[0]==0xab0000
n=struct.unpack_from('<H',b,pe+6)[0]
o=pe+24+struct.unpack_from('<H',b,pe+20)[0]
secs=[struct.unpack_from('<8s4I',b,o+i*40) for i in range(n)]
def read(va,n):
    for _,vs,rva,size,raw in secs:
        off=va-0x400000-rva
        if 0<=off and off+n<=size:return b[raw+off:raw+off+n]
    raise ValueError(hex(va))
src=source()
seen=set()
for name,target,count in [('screen',0x761150,18),('secondary',0x753bd0,110),('offset',0x5645c0,42),('lookup',0x782420,2),('root',0x784170,43),('raw',0x71d160,100),('glyph',0x4b6f10,3)]:
    sites=hex_array(src,name+'_sites')
    assert len(sites)==count
    for va in sites:
        assert va not in seen;seen.add(va)
        d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
    print(name,count,'PASS')
d=read(0x4777a0,5);assert d[0]==0xe8 and 0x4777a5+struct.unpack_from('<i',d,1)[0]==0x75b330
print('mode 1 PASS')
d=read(0x4936b8,5);assert d[0]==0xe8 and 0x4936bd+struct.unpack_from('<i',d,1)[0]==0x785580
assert read(0x785580,10)==bytes.fromhex('56 8b 74 24 0c 57 8b 7c 24 0c')
assert read(0x8ad744+28*8,8)==bytes.fromhex('000000400000c03f')
assert read(0x88f844+28*8,8)==bytes.fromhex('0000003fabaa2a3f')
for va,target,sig in [(0x493707,0x784170,'51 56 8b f1 8b 46 08 85 c0'),(0x785662,0x71d160,'51 d9 05 d8 ff 9a 00 53 d8 4c 24 18')]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target
    assert read(target,len(bytes.fromhex(sig)))==bytes.fromhex(sig)
print('CSD canvas, draw sites and original table signatures PASS; total',len(seen)+3)
for mode in range(23,29):
    print('mode',mode,'scale',struct.unpack('<2f',read(0x8ad744+mode*8,8)), 'inverse',struct.unpack('<2f',read(0x88f844+mode*8,8)))

wr=hex_array(src,'wrapper_returns')
assert len(wr)==276
for ret in wr:
    d=read(ret-5,5);assert d[0]==0xe8 and ret+struct.unpack_from("<i",d,1)[0]==0x5672a0
print("276 wrapper return addresses PASS (not patched)")
assert read(0x5aebbc,6)==bytes.fromhex('ff a2 58 01 00 00')
for va,target in [(0x5bbc4a,0x493660),(0x5b3d77,0x493660)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target
for name,target in [('menu_outer',0x5672a0),('menu_direct',0x4b8090)]:
    rets=hex_array(src,name)
    for ret in rets:
        d=read(ret-5,5);assert d[0]==0xe8 and ret+struct.unpack_from('<i',d,1)[0]==target,hex(ret)
    print(name,len(rets),'PASS')
print('Menu tail and list update sites PASS')

assert read(0x5763a0,13)==bytes.fromhex('81 ec dc 00 00 00 d9 84 24 f4 00 00 00')
for va,target in [(0x57de93,0x5763a0),(0x573d16,0x493660)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target
for vt in (0x8b769c,0x8b7f5c,0x8b85f4,0x8b8784,0x8bbd0c,0x8bbec4):
    assert struct.unpack('<I',read(vt+0xc8,4))[0]==0x573ca0
    assert struct.unpack('<I',read(vt+0x10,4))[0]==0x57df30
print('Selectable window signatures PASS')
for ret in (0x5b1a39,0x59c19d,0x58209e,0x5c8fe2,0x5c904b):
    d=read(ret-5,5);assert d[0]==0xe8 and ret+struct.unpack_from('<i',d,1)[0]==0x5672a0
for va,target in [(0x572b5f,0x5645c0),(0x59c078,0x493660),(0x59bfa6,0x493660),(0x581f04,0x493660),(0x5734cb,0x493660),(0x5736b1,0x493660),(0x573700,0x493660),(0x573731,0x493660)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target
assert struct.unpack('<I',read(0x8bfdac+0x10,4))[0]==0x573780
print('Expanded menu and safe-area signatures PASS')

for va,target in [(0x576d88,0x5c0b60),(0x57e094,0x576c30),(0x57df1d,0x574eb0),(0x574f0e,0x493660),(0x5c900f,0x567300),(0x5c9089,0x567300),(0x5c90f2,0x567340),(0x5820e2,0x567340),(0x5821dc,0x567300)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
print('9 new call-site signatures PASS (one new hook)')
for va,target in [(0x584e30,0x5672a0),(0x584f57,0x5672a0),(0x6485d3,0x4b7aa0),(0x4b7adc,0x4b8090),(0x648476,0x753bd0)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
for vt in (0x8b91e4,0x8b9384,0x8b94a4,0x8b95c4,0x8b96ec):
    assert struct.unpack('<I',read(vt+60*4,4))[0]==0x584d60
assert struct.unpack('<I',read(0x8e8388+4*4,4))[0]==0x648410
print('World label call sites and RTTI vtable slots PASS')

for va,target in [(0x587b43,0x5672a0),(0x50ba7e,0x4b7c30),(0x50ba93,0x4b7a60),(0x4b7a8f,0x4b8090),(0x5b8da2,0x573870),(0x5b015d,0x753bd0),(0x5b0441,0x753bd0),(0x6a967d,0x493660)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
print('Refinement call-site signatures PASS')

for va,target in [(0x4b8463,0x4b8090),(0x5727a2,0x493660),(0x5727f2,0x784170),(0x584d44,0x585f80),(0x58363e,0x5724f0)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
assert struct.unpack('<I',read(0x8b6ea4+4,4))[0]==0x5726e0
assert struct.unpack('<I',read(0x8b6ea4+0x10,4))[0]==0x5727b0
assert read(0x4b8090,6)==bytes.fromhex('81 ec e4 00 00 00')
print('Dialogue recursive layout, projection and next-page signatures PASS')

# Radar patch is scoped to a frame method, small camera mode and first depth-clear viewport.
assert read(0x59e190,6)==bytes.fromhex('83 ec 08 53 8b d9')
assert struct.unpack('<I',read(0x8bb908,4))[0]==0x59e190
assert read(0x5d4b09,5)==bytes.fromhex('a1 90 fe 93 00')
assert read(0x5d540b,6)==bytes.fromhex('ff 91 bc 00 00 00')
for va,target in [(0x59e1f9,0x493660),(0x59da53,0x493660)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
p=struct.unpack('<2f',read(0x88f7e4+28*8,8))
assert abs(p[0]-.75)<1e-6 and abs(p[1]+.6722222)<1e-6,p
assert struct.unpack('<2f',read(0x88f844+28*8,8))==(0.5,0.6666666865348816)
print('Radar frame, camera preset, viewport and CSD signatures PASS')

for ret in (0x5a962e,0x5a979d,0x5ab63a,0x5ab8be):
    d=read(ret-5,5);assert d[0]==0xe8 and ret+struct.unpack_from('<i',d,1)[0]==0x4b7a60,hex(ret)
print('Character-edit font producer signatures PASS')

assert read(0x59aca0,6)==bytes.fromhex('81 ec 88 00 00 00')
for va in (0x59b03c,0x59b0b0,0x59b11a,0x59b14e,0x59b1b7,0x59b1eb,0x59b222):
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==0x59aca0,hex(va)
# Verify both original CSD cast locals and centering stores.
for va,signature in [(0x5ab468,'8d 54 24 20 52'),(0x5ab713,'8d 44 24 20 50'),(0x5ab555,'d8 6c 24 28 d9 5c 24 28'),(0x5ab88f,'d8 6c 24 28 d9 5c 24 28')]:
    v=bytes.fromhex(signature);assert read(va,len(v))==v,hex(va)
print('World marker calls and centered character creation signatures PASS')

for va,target in [(0x5a9018,0x785a40),(0x5a93b3,0x493660),(0x64dd20,0x784170),(0x5a8fc2,0x5a8640)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
assert read(0x5a9035,6)==bytes.fromhex('89 35 98 e8 d5 00')
assert read(0x5a8ec1,13)==bytes.fromhex('c7 06 38 c8 8b 00 c7 00 30 c8 8b 00 e8')
assert read(0x8bc7b0,9)==b'edit_pos\0' and read(0x8bcbfc,4)==b'oya\0'
print('Character editor parent anchor and project signatures PASS')

# Name-input shared renderer: verify both callback stores and exact producers.
for va,target in [(0x5aa6c9,0x4bd330),(0x5aa6d3,0x4bd350)]+[(r-5,0x4b78a0) for r in (0x4c18c3,0x4c195f,0x4c1bb5,0x4c1c1d,0x4c1d49,0x4c1df5)]+[(r,0x4b6070) for r in (0x4c1ee2,0x4c20e5,0x4c2187,0x4c21df,0x4c2232,0x4c227d,0x4c22fa,0x4c234b,0x4c2397,0x4c240f,0x4c2483,0x4c250a)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
assert read(0x4bd33c,6)==bytes.fromhex('89 88 48 06 00 00')
assert read(0x4bd35c,6)==bytes.fromhex('89 88 4c 06 00 00')
assert read(0x5aa6c4,5)==bytes.fromhex('b9 60 81 5a 00')
assert read(0x5aa6ce,5)==bytes.fromhex('b9 00 86 5a 00')
print('Character name input callbacks, glyph and rectangle signatures PASS')

for va,target in [(0x595936,0x785a40),(0x595942,0x493660),(0x5959be,0x784170),(0x59590d,0x4894a0)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
assert read(0x59592c,10)==bytes.fromhex('8b 54 24 18 8b 44 24 14 52 50')
assert struct.unpack('<I',read(0x8baae4+4,4))[0]==0x5957f0
assert struct.unpack('<I',read(0x8baae4+0x10,4))[0]==0x595950
print('Level-up projection, cast arguments, update and draw signatures PASS')

# Verify owner-scope prototype: one call covers all ranking glyph producers.
for va,target in [(0x5c7317,0x5c6690),(0x5c724e,0x493660),(0x5c7345,0x784170),(0x5c6516,0x572b20)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
assert read(0x5c6506,16)==bytes.fromhex('c744240800004442c744240c0000ca42')
assert read(0x5c717b,3)==bytes.fromhex('c20400')
assert struct.unpack('<I',read(0x8bf89c+4,4))[0]==0x5c71e0
assert struct.unpack('<I',read(0x8bf89c+0x10,4))[0]==0x5c7320
print('Ranking owner scope signatures PASS')

assert struct.unpack('<I',read(0x8bc840,4))[0]==0x5a9400
assert read(0x5a9400,8)==bytes.fromhex('55 8b ec 83 e4 f8 6a ff')
d=read(0x5a94b5,5);assert d[0]==0xe8 and 0x5a94ba+struct.unpack_from('<i',d,1)[0]==0x5ab240
assert read(0x5a97d8,1)==b'\xc3' and read(0x5ab8f9,3)==b'\xc2\x08\x00'
print('Creator owner virtual slot, shared row helper and return ABIs PASS')

assert struct.unpack('<I',read(0x8bbed4,4))[0]==0x57df30
assert read(0x57df30,6)==bytes.fromhex('83 ec 34 56 8b f1')
d=read(0x5a0a20,5);assert d[0]==0xe8 and 0x5a0a25+struct.unpack_from('<i',d,1)[0]==0x572c70
print('Lobby action owner and constructor PASS')

# Both text and graphics passes must be independently verified.
for vt,target in [(0x8b769c,0x578d00),(0x8b7f5c,0x57dd10),(0x8b85f4,0x57dd10),(0x8b8784,0x57dd10),(0x8bbd0c,0x57dd10),(0x8bbec4,0x578d00)]:
    assert struct.unpack('<I',read(vt+8,4))[0]==target,hex(vt)
assert read(0x57dd10,6)==bytes.fromhex('83 ec 34 56 8b f1')
assert read(0x578d00,9)==bytes.fromhex('81 ec 94 00 00 00 53 8b d9')
d=read(0x578d09,5);assert d[0]==0xe8 and 0x578d0e+struct.unpack_from('<i',d,1)[0]==0x57dd10
assert read(0x57df29,1)==read(0x578e74,1)==b'\xc3'
print('Six selectable text slots, nested list call and method return ABIs PASS')

# Low-atlas queue provenance and geometry ABI; no enqueue entry patch.
for va,sig in [(0x5c0b60,'a1 b8 e8 d5 00'),(0x5c1986,'8b 43 28 8d 14 07 8b 02'),(0x5c19a2,'68 00 00 00 44 8d 74 24 24 8d 4c 24 2c'),(0x5c1a00,'83 ec 10 57 8b 7a 08'),(0x5c19ee,'c7 43 24 00 00 00 00'),(0x5c1caf,'c2 04 00'),(0x5c19b4,'84 c0 74 15 8b 4a 28'),(0x576e24,'f3 a5 ff 40 24'),(0x576ea0,'f3 a5 ff 40 24'),(0x576f1a,'f3 a5 ff 40 24')]:
    expected=bytes.fromhex(sig);assert read(va,len(expected))==expected,hex(va)
for va,target in [(0x5c19af,0x5c1a00),(0x5c19d8,0x71d9b0),(0x57e094,0x576c30),(0x576d88,0x5c0b60)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
print('Low atlas queue slot, geometry ABI, flush and inline append signatures PASS')

# Shared tail generator: projected point pointer, native vector subtraction and four vtables.
assert read(0x5856c1,17)==bytes.fromhex('8d442430508dbee00000008d4c245c5751')
assert read(0x779e40,11)==bytes.fromhex('8b442408d940048b4c240c')
assert read(0x58575d,11)==bytes.fromhex('8d4c2424518d5424585752')
assert read(0x58579e,11)==bytes.fromhex('8d4c2430518d5424645752')
# Verify EDI remains the speaker pointer after its load and until all three calls.
assert read(0x5856c6,6)==bytes.fromhex('8dbee0000000')
for va in (0x5856d2,0x585768,0x5857a9):
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==0x779e40
for vt in (0x8b91e4,0x8b9384,0x8b94a4,0x8b96ec):assert struct.unpack('<I',read(vt+0x100,4))[0]==0x585680
assert struct.unpack('<I',read(0x8b95c4+0x100,4))[0]==0x589160
print('Shared tail vector and four owner slots PASS')

assert read(0x57bc40,9)==bytes.fromhex('81ec88000000538bd9')
assert read(0x573780,9)==bytes.fromhex('568bf18b8694000000')
# Both message render passes: identical owner methods, no stack args.
for vt in (0x8b695c,0x8ee134,0x8b7504,0x8b78d4,0x8b7a64,0x8b7c24,0x8b8f64):
    assert struct.unpack('<I',read(vt+8,4))[0]==0x57bc40
    assert struct.unpack('<I',read(vt+0x10,4))[0]==0x573780
assert read(0x57bdaf,1)==b'\xc3' and read(0x5737c3,1)==b'\xc3'
print('Seven message window text and draw slots PASS')
# Native frame pacing and exact line-window virtual slots.
d=read(0x775b43,5);assert d[0]==0xe8 and 0x775b48+struct.unpack_from('<i',d,1)[0]==0x75e9b0
assert read(0x75e9b0,6)==bytes.fromhex('55 8b ec 83 ec 58')
assert read(0x75e993,11)==bytes.fromhex('a3 10 c6 a6 00 89 15 14 c6 a6 00')
assert read(0x571c10,9)==bytes.fromhex('81 ec 8c 00 00 00 53 8b d9')
assert read(0x571dd0,8)==bytes.fromhex('8b d1 8a 42 21 83 ec 60')
assert struct.unpack('<I',read(0x8b6d7c+8,4))[0]==0x571c10
assert struct.unpack('<I',read(0x8b6d7c+0x10,4))[0]==0x571dd0
assert read(0x571dc2,1)==read(0x571e76,1)==b'\xc3'
assert read(0x571e2d,8)==bytes.fromhex('c7 44 24 08 c8 00 00 00')
print('Turbo pacer and announcement owner signatures PASS')

# Large-map camera load, fixed frame dimensions, and native sprite-number ABI.
assert read(0x5d4a83,5)==bytes.fromhex('a190fe9300')
assert read(0x5960c0,6)==bytes.fromhex('81ec9c000000')
assert read(0x596589,3)==bytes.fromhex('c20c00')
for va in (0x595f6a,0x595fe7,0x5960b4):
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==0x5960c0
assert struct.unpack('<I',read(0x8b85f4+0x10,4))[0]==0x57df30
print('Large map and sprite-number calls PASS')

# Palette and CP family: verify the existing rendering path, both CP project
# updates, all three CP text producers and its safe-area position query.
for va,target in [(0x56bc39,0x493660),(0x570197,0x493660),(0x5701ab,0x493660),(0x570261,0x784170),(0x570282,0x4936f0),(0x57085e,0x785690),(0x57093c,0x5672a0),(0x570a0c,0x5672a0),(0x570a90,0x5672a0),(0x56f6ed,0x5645c0)]:
    d=read(va,5);assert d[0]==0xe8 and va+5+struct.unpack_from('<i',d,1)[0]==target,hex(va)
print('Palette and CP update, draw, anchor and font signatures PASS')
