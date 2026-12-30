"""Pinned AOTI offline spatial request and game-side voice topology receipts."""
import hashlib
import struct
import sys
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
SPANS = '''owner_ctor 76ed40 334 0b648be769937934492b22aa6b6a71e421673237d6d4ffdb805ee0c7068bd96b
owner_factory 76ef00 112 77c22580a32ad1cd47de3092b146c0f656a6ee5eceae35b04dc4922c65f0b849
listener_set 76efa0 61 19f88be4f74a2ec269b7cad4e71b704a539be7e5c89d17eb0b22980cfb1d3e39
listener_wrapper 754640 33 a6493fd8f51e5b001f13e60980018733a5c7164175f88ed902f7e33c8a358dd5
camera_matrix_listener 489dc0 207 a47b1a739369391d5bf5b981454cdc9a32d3ad21e2b60c25a873aee795135c63
camera_index_listener 4abdae 49 30b4b6880a0410c2b5e018827e7061a1cfbc6cc3a98bf82ab5b6e2351fcd3329
camera_index_target 489140 89 f60347fa4133cbf30ec2fd8bfd54dbd6ff8574ecc0117534257894cec48a1921
camera_index_position 489200 39 cf01f9a211946931fb75f2021866840ae8e05a7dad2d0e6677fceef8fb82c53e
camera_target_getter 4886e0 96 b8e7fba475f66dc6a264c02ddd676fced56ad861a21954ca0dfb88ab7b6ee1fc
camera_position_getter 4887a0 50 0943fdc83f8474e019f8a3303a6bcd3c23f15f21d4008895b5f3c7636831b09c
polar_encode 770ad0 329 041f3d0d244bb0f2116e8b3650bb9fa8ef3f03b6da929379911af8d44390c619
squared_distance 77a1e0 38 75cc6524b1ae03d56a7520a1138654839c4ffaa58a4c8bbfd9628a49e59df897
vector_sub 779c70 37 bec3cc0eda7f677e53458b4bfcfed3f2c546f97ad607a8ff31c49916371008cf
vector_dot 779ac0 31 7ab81ef75aaeb8fdc804bd92be5aff0fe4b42e0a6f4ca6c8a8b3028fa8072a38
atan2 47e880 11 0d0bdf55d2109243dd459f61a871ebb726dcb8c477dbf262aa1047b2c100c6cb
sqrt 44d8f0 7 6a9288ec74ac316568f99c1082f7fe146f57cf2af3a34ba4c989052209a3d807
polar_decode 776510 389 0fae7e340e030a2048383bbd1f8e2a414947ac72eb1b2a196cabd5e849cd1f3f
matrix_identity 71b960 59 fcdc1fafe966e0fc096884d589d4699db499f8758316ded142ea1b849bc34cfa
matrix_rotate_y 71bda0 244 580df7f748c8a1c7f4efcca14a420edefc82a91c8668c3ba130d92867ba97181
matrix_translate 71c300 137 69195751e8d6557d2c75daa4b75e69c880e2cafe93559fd570ea86826660d8f1
matrix_extract 71c7a0 26 43f4fd680a3e33aea9427659a3789c6ff1d96c08191674e97bb3c289dc146dbc
gain_set 76f390 31 7facddc975bc79b48db01bbc7e9663761446e48f69888331ac324a13dd08c968
gain_apply 770df0 30 5e1cfd5585c1fea228386e234e4f8fd111a68c3d5963419a6e42f41eeafe64ef
gain_wrapper 7545a0 31 27b66e4539f6dedc6d17631e9b2650d78a790758bcfb312996c4c004cfed2ac6
voice_select 770c20 250 647587650bc206c6cd01d70cfc67a9eb2b18ec40811b8863cc3befd02a4b101b
focus_delay 76f005 134 7dcbca0a14dfa7bb09efd8ce0d15210d84243ddcb1c620e98f7874f4c76c9dd7
voice_tick 76f19c 103 d55e6959e1963a1691bec0cca04e923c3a069f5cbcc13651ed1cda6aa91061a0'''
CALLS = '''46e364 754640
489e83 754640
4abdd4 754640
51af13 754640
63e561 754640
75465a 76efa0
76efba 402590
76efd2 402590
76ef3b 776310
776331 76ed40
770b02 77a1e0
770b33 44d8f0
770b7c 47e880
770bac 47e880
77a1f2 779c70
77a1fd 779ac0
77656f 71b960
77659d 71bda0
7765cc 71c300
7765de 71c7a0
776680 7cfdf0
76f5d4 770ad0
76f638 770df0
7545b8 76f390
5ccdd6 7545a0
6c9766 7545a0
7764fa 76efe0
7764ff 7cd8f0
6c9778 754150
754168 76e390'''
SLOTS = (0x76f6a8, 0x76f873, 0x76fc38, 0x76fd57, 0x76ff1d, 0x770014, 0x7703c2, 0x770528)


def verify(archive):
    with ZipFile(archive) as z:
        b = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(b).hexdigest() == SHA
    pe = struct.unpack_from('<I', b, 60)[0]
    opt = pe + 24
    count = struct.unpack_from('<H', b, pe+6)[0]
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
        name, a, n, sha = line.split()
        assert hashlib.sha256(read(int(a,16),int(n))).hexdigest() == sha, name
    for line in CALLS.splitlines():
        a, t = (int(x,16) for x in line.split())
        op, rel = struct.unpack('<Bi',read(a,5))
        assert op == 0xe8 and a+5+rel == t, line
    assert struct.unpack('<I',read(0x85a35c,4))[0] == 0x776510
    for a in SLOTS:
        assert read(a,3) in (b'\xff\x52\x0c',b'\xff\x50\x0c'), hex(a)
    constants = {0x85a134:160000.,0x909e84:400.,0x90999c:255.,0x85a538:3.1415927410125732,
                 0x9099a4:2.,0x909ad4:360.,0x909a18:127.,0x85a130:0.8999999761581421,
                 0x909a04:182.04443359375,0x85a398:0.05000000074505806}
    for a, expected in constants.items():
        assert struct.unpack('<f',read(a,4))[0] == expected, hex(a)
    print(f'{len(SPANS.splitlines())} spans, {len(CALLS.splitlines())} calls, {len(SLOTS)} virtual dispatch sites, vtable and {len(constants)} constants PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
