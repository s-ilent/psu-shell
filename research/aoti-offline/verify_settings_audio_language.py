"""Verify original audio allocation, language selection and texture-mode receipts."""
import hashlib
import struct
import sys
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
SPANS = '''sound_root 00774EB5 63 be23686ad744ad440b784481dc634a89bbdde49acf6506b293e4eab164e9d23e
sound_root_getter 00775140 10 f4bb7b6188789646c4b45cbb551f724da4f9f6dc827a0d97e9d78dd67db6f4f5
sound_config 0077635C 114 fca500a60eb8beb9041389d45b0e84d4976424d99f241ef787791cbfc14a327d
sound_copy 007CD1ED 142 1c75b94eb3db02ccbd182ef2048debefa22148ba8f8c953a271640a3434c0ce7
sound_secondary_A 007CF140 288 b74cb253521ec596caf17d511dfa9d021ebbb4016a7f44d471e9855f3ed57044
sound_secondary_B 007D4AC0 192 08cdf4fea002b217b57c9632f67c19c9915edf0a4872bc1106267dfddeb12786
sound_query_iid 0086C75C 16 6ce9f4c4ad140b776f62499a83167d8f89b17de26102acc24d02a1612654da10
sound_primary 00774F7B 59 897e375254905c274be65dda0791021e8a782020f2127754d6b1b42b4aaa1268
sound_format 00774FED 173 232c7f49276f8e28fc61cac3c12d83d63f9270cd7db0abe29f9243379b7783fe
language_selection 005CB790 166 558fb9aecbe7c87c2684e4883573d31cb96cdb5cdfc6f4699f3991f049f97e02
language_locale_table 008C0150 36 5908313bef995de7817f2ee6db0e60ae2e62a79e281dbd53782b30e2e84f1e54
language_suffix_table 00896B80 80 787aa40f4ad54f9ef6e422769e3332325af110899a5c3f2224f42f4d476f5eeb
language_resource_seed 004F1950 188 3485c69e09ad11971c05803b44edccc85ff4525a2667ec63b1ed2289f9370695
language_resource_jump_table 004F1A0C 16 459f69fb87578a78edc89987b4b10cb9b4cf0aa64e1ffff612cb6b49c7ce3914
language_resource_filename 0060BC71 161 33d7e0c1568a22307017b02ea633df44d9b307918f0251194ac8c07e20b9b80f
language_filename_format 008C6A04 9 d9cefcecfff263fea4e8f646023e727aa9387b345b7510aec16b6aa0dc17318d
language_bin_format 008AE014 9 7331b053127e677cdf7ea211233fd367ceb48573a9c26ac4863ff9a4ceeaf279
language_asset_iteration 004AD190 141 15970048189c8a7313e368326552250e512f088d84f3e9b2f87cdd200dd68595
texture_settings_copy 005CB760 34 4c8f2dd6b1f43e3580123d29092cd72882a38f341d4a51af1093ac77ce07a627
texture_mode_override 0054CF84 111 8f0c2d1b7ac1e7c11b80fbc81f1c79d9cbc61fd5edc171f10fc9b206d56e6a0d
texture_mode_forward 004F7BC2 25 2ff0f7459638049c635afc0a53bb9ac9fb9835dec7de3d56f784e5c3a94adfbd
texture_mode_flags 0077411C 89 ee9e68105f6bbaa0005e35759b6bfd6df921d2c2074564c3bc84457e8895b2dd'''
CALLS = [(0x774ebe, 0x7ffcb0), (0x77635c, 0x775140),
         (0x776384, 0x758530), (0x7763c1, 0x7cd1b0),
         (0x7763c9, 0x7cedf0), (0x7d0756, 0x7cf140),
         (0x7d358d, 0x7cf140), (0x7d158d, 0x7d4ac0),
         (0x7d5198, 0x7d4ac0), (0x476e11, 0x5cb560),
         (0x5cb7be, 0x758530), (0x5cb7cc, 0x7e8350),
         (0x5cb7df, 0x7eab30), (0x5cb811, 0x7eab76),
         (0x476f7c, 0x4f1950), (0x60bcb8, 0x75cd40),
         (0x60bce1, 0x755ae0), (0x4ad1ca, 0x7e8474),
         (0x54cf7f, 0x755f30), (0x54cfcf, 0x755f30),
         (0x4f7bd3, 0x75cef0), (0x77416b, 0x71ef20)]


def verify(archive):
    with ZipFile(archive) as z:
        data = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest() == SHA
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    machine, count = struct.unpack_from('<HH', data, pe+4)
    assert machine == 0x14c
    opt = pe+24
    assert struct.unpack_from('<H', data, opt)[0] == 0x10b
    base = struct.unpack_from('<I', data, opt+28)[0]
    assert base == 0x400000
    size = struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<IIII', data, opt+size+40*i+8) for i in range(count)]

    def read(va, n):
        for _, rva, raw_size, raw in sections:
            offset = va-base-rva
            if 0 <= offset and offset+n <= raw_size:
                assert raw+offset+n <= len(data)
                return data[raw+offset:raw+offset+n]
        raise AssertionError(hex(va))

    for line in SPANS.splitlines():
        name, va, length, sha = line.split()
        assert hashlib.sha256(read(int(va,16),int(length))).hexdigest() == sha, name
    for site, target in CALLS:
        opcode, rel = struct.unpack('<Bi', read(site,5))
        assert opcode == 0xe8 and site+5+rel == target, hex(site)
    assert read(0x7ffcb0,6) == bytes.fromhex('ff2564308500')
    assert read(0x7cf208,3) == bytes.fromhex('ff520c')
    assert read(0x7d4b6f,3) == bytes.fromhex('ff560c')
    assert read(0x774fb3,3) == bytes.fromhex('ff500c')
    assert read(0x77504d,3) == bytes.fromhex('ff5238')
    assert read(0x8c0150,4) == b' \t\0\0'
    assert struct.unpack('<8I',read(0x8c0154,32)) == (0x11,0,9,1,0xc,3,7,4)
    suffixes = [read(0x896b80+i*8,4).split(b'\0')[0].decode('ascii') for i in range(10)]
    assert suffixes == ['_J','_AE','_BE','_F','_G','_S','_I','_K','_CS','_CT']
    assert struct.unpack('<4I',read(0x4f1a0c,16)) == (0x4f197a,0x4f197a,0x4f1962,0x4f196e)
    print(f'Audio/language/texture: {len(SPANS.splitlines())} byte spans, {len(CALLS)} direct calls, five COM/thunk checks and language tables PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
