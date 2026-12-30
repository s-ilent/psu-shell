"""Read-only AOTI offline gain topology and native output dispatch receipts."""
import hashlib
import struct
import sys
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
SPANS = '''00776710 89 510a6152d0c15d521c20fd1f36925adb2bb2cbafcca19fa6ca36af4c6e614c30
007cfcc0 295 03f49a3a5014bbdeeae9c2735bbc454b78fd8fe898acd67eea4e8713b439ecf3
007cf480 431 a37ec79e023fbf54f59e0d1c09e771b3633142f9c17c928e0374a35c448a508d
007d0f20 567 328bf7e951f4beb2f020ce9221169d7cec6cdd0d6537d232aead1e7c978ecc5e
007d4dc0 113 f9e2acc874be05b4b29a656effc8bd0d208f206767a27f5c9d6e3fe3c3153512
007cf800 307 d093a8234075a8aad019151efaf6d55aef8c7315c617d52da7892d34de91def7
007d1fa0 722 9059d96ab64fc2f40a21ae4539e242ca06dc0a5723eeb29f0fce47852db6d71e
007d6524 91 93cfacb9d70d25f1a53e128dd4c90548c60c7a97e5a661ad8e87d5754b6dc52b
0076e390 178 e32f0f728cadf89f02984da1b254bdff14799402960249c12276c646f74c9c7c
0076e450 135 90b51eb18c24b72d70e29cbe6ec9a48779c2804714250b8d4f4a3abf83cc961f
00800130 28 0ca6342a4d5f6f5c3704edfa897364da7f72d0a158b5e176ae15a454e16caad7
00801cd0 83 7bbe66f47032cce2d90b2a22122f618c79832864e0c42275ca2fd4f9f2cd8146
00801b20 81 ca92fae5b44fb89cc0314d4be2f51b0eb4486e2fab656629fa3d30f229e4727d
00801390 131 52149f4b0ad4b01c8b97c4801780f9249bae20156e00b9f87797987e62cdbe00
00801420 114 d4068a059c894a395a0b5729a0bfce8458fd033534e57312ea5c5dd704cfe03e
00804380 211 08bdef46c8d78a41e632715f4603cb6ee827598501a0c0e6557f7d00dd12ae4f
00804460 127 d600fae6c1bc9b7e110c1fc4728ae6ac86b762cda0d14c63add8fd97d1cb6be6
00803c80 36 289837aaeed4a673fbc9eb562394a51d62d9cb6dd5beb40f6a10fd66b7ac8d3b
00803cc0 30 a92dba7f6446fc643e2797de1d0a8812fc52605d1b3de6826eaf9a741ba1531b
007430e0 92 b2b08f451ecc29701a17594255d2bef7fe13924300e7ca3dc4ee895645ceb3ac
007499f0 43 0f112d9bddb1cc10f7f7cd7453dc4bf9cba28f2a95eda65dbcfd729396cb9126
0074d2d0 84 fa812bf92eb37dc8ac5c20f7d362ab012cb304966fee00c25d438e31a26d6e81
0074c0e0 129 e98fe3aa95aa48d696ea1651a76ad6546d34c3cdc95da359750ecb72666ad173
00803ee0 36 862bcd160a289823e683e909313a68575cb30947d3133c871636afb9d09749c2
008025d0 142 c183ef446492e5eab46eca7df9d0020ebaedd2d11cc89d19fe4ab7c3b4858bea
0074d330 130 afaaf7b13a29b8f7bda89c92f5d4d7c76ca427bad97c9923584e072dd7c35519
0076f19c 376 22f0377de6c87e9fa011d2e460320824dd9895b5189fb0529a5d512dc64d5cb7'''
CALLS = '''776754 7cfcc0
7cf888 7cf480
7cfd6c 7cf480
7d0176 7cf480
7d1677 7d0f20
7d18e3 7d0f20
7d3671 7d0f20
7d38c0 7d0f20
7d4e20 7d4ba0
7d5331 7d4ba0
7ceb86 7d6280
7d653a 7d1fa0
7d656f 7cf800
7d213f 7d4dc0
7d2198 7d4dc0
7d6c80 7d4dc0
76e3fc 800130
76e484 800150
80013f 801cd0
801d14 801b20
801b40 804460
801d58 801390
8013fa 804380
801be1 801420
801d84 801420
801ec8 801420
801441 803fb0
801476 803fb0
803cd5 743870
74387f 7430e0
74311d 7499f0
743133 7499f0
749a0e 74d2d0
74d2f9 74c0e0
802623 74d330
802643 74d330
802652 74d330
803248 74d2d0'''
SINKS = '''7cf8a3 ff523c
7cfd87 ff523c
7d0191 ff523c
7d1685 ff573c
7d18f5 ff503c
7d368a ff523c
7d38d9 ff523c
7d4e2a ff533c
7d533f ff503c
74c14e ff523c'''
CONSTANTS = '''909a98 8180803b
863d20 0402013c
856fd8 0000000000003440
909b70 00401c46
909cd8 0000c8c2
909980 cdcccc3d
8552bc 0000c842
9099a0 0000003f
9099a8 0ad7233c
8bf0a4 0ad7a33b'''


def verify(archive):
    with ZipFile(archive) as z:
        b = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(b).hexdigest() == SHA
    pe = struct.unpack_from('<I', b, 60)[0]
    opt = pe + 24
    assert b[pe:pe+4] == b'PE\0\0'
    machine, count = struct.unpack_from('<HH', b, pe+4)
    assert machine == 0x14c
    size = struct.unpack_from('<H', b, pe+20)[0]
    assert struct.unpack_from('<I', b, opt+28)[0] == 0x400000
    sections = [struct.unpack_from('<IIII', b, opt+size+40*i+8) for i in range(count)]

    def read(a, n):
        for _, va, rs, raw in sections:
            off = a-0x400000-va
            if 0 <= off <= rs-n:
                assert raw+off+n <= len(b)
                return b[raw+off:raw+off+n]
        raise AssertionError(hex(a))

    for line in SPANS.splitlines():
        a, n, sha = line.split()
        assert hashlib.sha256(read(int(a,16), int(n))).hexdigest() == sha, line
    for line in CALLS.splitlines():
        a, target = (int(x,16) for x in line.split())
        op, rel = struct.unpack('<Bi', read(a,5))
        assert op == 0xe8 and a+5+rel == target, line
    for line in (SINKS+'\n'+CONSTANTS).splitlines():
        a, code = line.split()
        assert read(int(a,16),len(bytes.fromhex(code))) == bytes.fromhex(code), line
    for a, target in [(0x85a364,0x776710),(0x86d644,0x803c80),(0x86d64c,0x803cc0),(0x86d73c,0x803ee0)]:
        assert struct.unpack('<I',read(a,4))[0] == target, hex(a)
    # Native A0/01 dispatch, including both indirection tables.
    assert read(0x7d6ec4+0x20,1) == b'\x02'
    assert struct.unpack('<I',read(0x7d6ea8+8,4))[0] == 0x7d6354
    assert read(0x7d6f88+1,1) == b'\x01'
    assert struct.unpack('<I',read(0x7d6f4c+4,4))[0] == 0x7d6524
    assert read(0x7d2257,9) == bytes.fromhex('83c63081fe00120000')
    assert read(0x7cf915,13) == bytes.fromhex('83c62c4383c53081fe80100000')
    assert read(0x7ce5ef,6) == bytes.fromhex('ff159c318500')
    print(f'{len(SPANS.splitlines())} spans, {len(CALLS.splitlines())} calls, {len(SINKS.splitlines())} volume sinks, {len(CONSTANTS.splitlines())} constants and native dispatch/bank guards PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
