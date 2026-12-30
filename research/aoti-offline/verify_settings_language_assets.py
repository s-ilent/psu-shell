"""Read-only receipts for language UI asset selection and bounded INI searches."""
import hashlib
import re
import struct
import sys
from zipfile import ZipFile

OFF_SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
ONLINE_SHA = '571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc'


def mapping(image):
    pe = struct.unpack_from('<I', image, 0x3c)[0]
    assert image[pe:pe+4] == b'PE\0\0'
    machine, count = struct.unpack_from('<HH', image, pe+4)
    assert machine == 0x14c
    opt = pe + 24
    assert struct.unpack_from('<H', image, opt)[0] == 0x10b
    base = struct.unpack_from('<I', image, opt+28)[0]
    size = struct.unpack_from('<H', image, pe+20)[0]
    sections = []
    for i in range(count):
        a = opt + size + i*40
        name = image[a:a+8].split(b'\0')[0]
        _, rva, length, raw = struct.unpack_from('<IIII', image, a+8)
        sections.append((name, base+rva, length, raw))

    def read(va, n):
        for _, start, length, raw in sections:
            if start <= va and va+n <= start+length:
                return image[raw+va-start:raw+va-start+n]
        raise AssertionError(hex(va))

    def literals(value, only_text=False):
        return [(start+m.start()) for name, start, length, raw in sections
                if not only_text or name == b'.text'
                for m in re.finditer(re.escape(struct.pack('<I', value)), image[raw:raw+length])]
    return read, literals


def verify(archive):
    with ZipFile(archive) as z:
        off, online = [z.read(n) for n in ('PsuIlluminusOff.exe', 'online.exe')]
    assert hashlib.sha256(off).hexdigest() == OFF_SHA
    assert hashlib.sha256(online).hexdigest() == ONLINE_SHA
    game, g_lit = mapping(off)
    launcher, l_lit = mapping(online)

    def u32(read, a):
        return struct.unpack('<I', read(a, 4))[0]

    def text(read, a):
        return read(a, 64).split(b'\0', 1)[0].decode('ascii')

    def call(read, site, target):
        op, rel = struct.unpack('<Bi', read(site, 5))
        assert op == 0xe8 and site+5+rel == target

    assert game(0x4b5734, 16) == bytes.fromhex('8b904406000033c985d28b151c3b9a00')
    assert game(0x4b5744, 39) == bytes.fromhex('0f95c18bc133c983ea03740a4a750cb901000000eb05b9020000008d144103d08b0495b0ac9600')
    assert game(0x4b576b, 11) == bytes.fromhex('8b0cb08b5424086a205152')
    for site, target in [(0x4b572f,0x758530),(0x4b5776,0x7e8350),
                         (0x500bfd,0x4b5710),(0x6488bf,0x4b5710)]:
        call(game, site, target)
    ids = struct.unpack('<6I',game(0x886ce8,24))
    assert ids == (0x2e,0x2f,0x31,0x32,0x37,0x30)
    columns = []
    for i in range(6):
        a = u32(game,0x96acb0+i*4)
        columns.append([text(game,u32(game,a+4*j)) for j in range(6)])
    expected = []
    for wide in ('','_w'):
        for lang in ('','_ger','_fre'):
            expected.append([base+wide+(lang if localized else '')+'.nbl' for base,localized in
                             [('ga_title',True),('ga_screenshot',False),('ga_window_cm',True),
                              ('ga_gameover',False),('de_loading',True),('ga_window',False)]])
    assert columns == expected
    # Literal occurrence bounds, not a pointer-flow proof.
    wrap = g_lit(0xa6b0f8, True)
    print('WORDWRAP absolute operand occurrences:', ', '.join(hex(x) for x in wrap), file=sys.stderr)
    assert wrap == [0x758ad4,0x759290,0x759299,0x7592b1,0x7592b9,0x7592dd]
    assert l_lit(0x4496e8) == [0x448d54]
    assert l_lit(0x449748) == [0x448d58]
    assert text(launcher,u32(launcher,0x47f184)) == 'AE'
    # Direct-call census in file-backed launcher text. Raw rel32 candidates
    # can include data or other instruction operands; this is a bounded search.
    start, length = 0x401000, 0x7d800
    code = launcher(start, length)
    def calls(target):
        return [start+i for i in range(length-4) if code[i]==0xe8 and
                start+i+5+struct.unpack_from('<i',code,i+1)[0]==target]
    assert calls(0x449748) == []
    assert calls(0x47e094) == [0x449779,0x449b26,0x449b80,0x449b9e]
    print('id\tstandard\tstandard_de\tstandard_fr\twide\twide_de\twide_fr')
    for id_, row in zip(ids,zip(*columns)):
        print(f'0x{id_:02X}',*row,sep='\t')
    print('Language assets: 36 filenames, 4 call edges, selector bytes, WORDWRAP/launcher bounded scans PASS',file=sys.stderr)


if __name__ == '__main__':
    verify(sys.argv[1])
