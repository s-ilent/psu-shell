"""Read-only receipts for unresolved original display/text/player settings."""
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

SPANS = '''color_normalize 0075926a 17 23b4383bf855171c6754bc22cf82d26d97363e09dfd728692549c4a4be3417dd
display_init 0075e096 61 27c2ff1e22a54543bac0f69a1019c9abe63e92a1b63cb1f5be74626a5976bb4e
format_setup 0075f1bc 76 19c2e1f2b2baa2067b28f7d025f006146bec6fce43a70e58b58a3a80bc2da72c
window_formats 0075f252 266 18fdff9c50a8bdde04c6aa8c9aa8affebcc2c2b9498bc4af2aa38c2d05b2e3d9
fullscreen_format 0075f392 49 c70d2eb53848de27261d3c957cb1a1d038eccff0712a979d6c65b3bb300051e4
adapter_format_list 0075f779 28 e8a3a9e2135e79031feb4eb3a4bf52875d9337f6b6df602f9fd9a765f6f881be
mode_640x480 0075f81c 18 c3b23aea27db70046a6d115ee4a9161ef88a3bda9f9552b4dd79839f21cc543e
adapter_format_output 0075f94e 35 c0cd1636681718f3d1e6bd73aca665a07982f41ea86405f880e0fd4305c524fe
adapter_checks 0075f9a8 197 46086873d05069d44ec0800a234f96ffd9cc18b4aca597496ebce23e1c14113e
text_owner_ctor 004c0580 48 be3474ad71180314e3871aef384b89ad7cb1e018c93be029b24848f0a8781f3c
text_owner_publish 004c067e 27 4067624d6e34a6481d18d0089cb20b465c3240fae382e473a0f6f8aeca3fa118
text_owner_alloc 004c26d6 42 fd1757f3cdd174a41bf3f700b965e1112643745eec6a6761b2ee99f0b4f07552
text_limits 004c120b 20 4c8ae023f0a02acbb4866803491bd87eb5cd52c264e7329bd0a576c12ea661ef
text_limit_read 005758d0 48 52d395de16125ae0d034e02b5bbdbf0ae5f733033d2622fee46d3f54826d2e76
text_limit_function 004bffa0 158 9d20114acd1f92a51360e4f7af07654b6bf9e07029d3db6fc3ed1616466f04f4
player_config_copy 005cb6d5 34 ca1263b244b25b5c00952f16eb319d20b3cc41d0c4765b392b0e4b4637669b8a
player_lod_select 004f2f10 287 60ca22b2eaf86c54ea0ca69a145bf8257f4bfca783380f8fd957ecfc3361f82c
player_lod_insert 004f3030 30 762d39a594b6af257a1e11d815e4b08bb1f2110b628c09e5db0cfe96f03a953f
player_lod_position 004f2e5c 15 f9d38b4f92e0424886d41af0136dafc264d11a6a5a49d0266a1288e703ffb07b
vector_subtract 00779c70 37 bec3cc0eda7f677e53458b4bfcfed3f2c546f97ad607a8ff31c49916371008cf
vector_squared 00779ac0 31 7ab81ef75aaeb8fdc804bd92be5aff0fe4b42e0a6f4ca6c8a8b3028fa8072a38
vector_dot 00779aa0 27 25ba150d2b6ea3f99c0599dccd2749583269c4a3901df515c470aea895b0e5b1
player_lod_init 0084eaf0 59 58aa25ddca7db2f03e3894b5bd5bc403f4a7ab133e70668c4362cd4de96c948d'''
CALLS = [(0x75f1c9,0x75f740),(0x75f1e2,0x758530),(0x75f2a3,0x75fba0),
         (0x75f2c6,0x75fba0),(0x75f309,0x75fba0),(0x75f32c,0x75fba0),
         (0x4c26fb,0x4c0580),(0x4c061e,0x4c11d0),(0x5758f3,0x4bffa0),
         (0x5cb6d5,0x758530),(0x52a17b,0x4f2f10),(0x52a189,0x4f2eb0),
         (0x4f2f22,0x779c70),(0x4f2f2e,0x779ac0),(0x4f2f47,0x4f3030),
         (0x4f2f70,0x4f3030),(0x4f2f86,0x779c70),(0x4f2fb9,0x779aa0),
         (0x4f3023,0x4f3030)]
LITERALS = {0xa6b0f0:[0x758a9e,0x75926b,0x759277],
            0xa6b0f8:[0x758ad4,0x759290,0x759299,0x7592b1,0x7592b9,0x7592dd],
            0xa6b174:[0x758e00,0x759566,0x75956f,0x759590,0x759599,0x7595cf],
            0x9a3b10:[],0xd619e8:[0x4f2f59,0x84eaf2],
            0xd619ec:[0x4f2fdc,0x84eb02],0xd619f0:[0x4f2ff1,0x84eb12],
            0xd619f4:[0x4f3009,0x84eb22]}


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    for line in SPANS.splitlines():
        name, va, n, digest = line.split()
        assert hashlib.sha256(read(int(va,16),int(n))).hexdigest() == digest, name
    for site,target in CALLS:
        op,rel = struct.unpack('<Bi',read(site,5))
        assert op == 0xe8 and site+5+rel == target, hex(site)
    def u32(va):
        return struct.unpack('<I',read(va,4))[0]
    for vtable,name in [(0x8af7e8,b'.?AVTTextInput@@'),(0x8b2338,b'.?AVTPlayerLODCtrl@@')]:
        col = u32(vtable-4)
        assert struct.unpack('<3I',read(col,12)) == (0,0,0)
        assert read(u32(col+12)+8,len(name)+1) == name+b'\0'
    assert struct.unpack('<10I',read(0x859dfc,40)) == (71,75,77,80,73,1,21,22,24,23)
    for i,threshold in enumerate((10000.,160000.,360000.,1000000.)):
        assert read(0x84eaf0+16*i,11) == b'\xc7\x05'+struct.pack('<If',0xd619e8+4*i,threshold)+b'\xc3'
    pe = struct.unpack_from('<I',image,0x3c)[0]
    sect = pe+24+struct.unpack_from('<H',image,pe+20)[0]
    assert image[sect:sect+8] == b'.text\0\0\0'
    _,rva,n,raw = struct.unpack_from('<4I',image,sect+8)
    base = struct.unpack_from('<I',image,pe+24+28)[0]+rva
    for value,expected in LITERALS.items():
        actual = [base+m.start() for m in re.finditer(re.escape(struct.pack('<I',value)),image[raw:raw+n])]
        assert actual == expected, hex(value)
    print('Final consumers: 23 spans, 19 calls, 2 RTTI identities, format table, 4 squared-distance initializers and 8 literal scans PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
