"""Read-only original online.exe configuration and launch receipts."""
import hashlib
import re
import struct
import sys
from zipfile import ZipFile

KEYS = '''VER PASSWORD SERVERSAVE CHATLOG MOUSE_OPERATION RESOLUTION WINDOW_MODE COLOR_MODE VSYNCWAIT WORDWRAP BUTTON_A BUTTON_B BUTTON_X BUTTON_Y BUTTON_L1 BUTTON_R1 BUTTON_L2 BUTTON_R2 BUTTON_L3 BUTTON_R3 BUTTON_SELECT BUTTON_START BUTTON_U BUTTON_R BUTTON_D BUTTON_L BUTTON_NOT_USE_1 BUTTON_NOT_USE_2 BUTTON_NOT_USE_3 BUTTON_NOT_USE_4 STICK2_INPUT_X STICK2_INPUT_Y RATE INT LOW_TEX CLIPPING_SCENE CLIPPING_OBJECT CLIPPING_ENEMY CLIPPING_PLAYER CALC_MOTION ANTIALIASING POSTEFFECT LOD0 LOD1 LODBUF MIPMAP ANISOTROPIC_FILTER SHADOW_LEVEL SHADOW_OBJ SHADOW_TARGET BGM SE STICKY_FOCUS SERVER_PORT AUTH_SERVER_PORT LANGUAGE MEDIA_PATH MOVIE_PATH BACKUP_PATH LOG_PATH SCREENSHOT_PATH BUFFER_TYPE SERVER_NAME AUTH_SERVER_NAME WND_MM_SC1 WND_MM_OPEN PL_MOVE_F PL_MOVE_B PL_MOVE_L PL_MOVE_R PL_ATK_A PL_ATK_B PL_PALETTE0 WND_AP_CP PL_CAM_BACK PL_SBJ WND_CONVERT PL_VEHICLE_ATK PL_VEHICLE_ACC WND_MM_SC2 WND_MM_SC3 WND_MM_SC4 WND_MM_SC5 WND_MM_SC6 WND_MM_SC7 WND_CS_UP WND_CS_DOWN WND_CS_DECIDE WND_CS_CANCEL SND_MOVE_U SND_MOVE_D SND_MOVE_L SND_MOVE_R WND_SORT ML_ANS'''.split()
SPANS = '''401a0c 311 3829c9b686c824d50d32121320cf7905ad33d504cc5a617828e343f476aa4862
401924 181 460ff3b3c0b0d5dc25f2c79ab2d062c0fef873c655af671b920895a8d20abe07
401e0c 415 5d5c9dbc48b61e82f91738154c41f753430ca60017f96bd581663a8c54cb9480
4026d2 388 137d91369b6c17f8a7fa33fd3796c6ccd69539426dd60f15a240f57aefa74620
4496e8 94 8b43e62999ea1c888b766f636d37d4e99ca72e54b31ff45ef89ac51e0d533a52
449748 107 644dbb1a2327e4c65b66a8b1c58dd59a5c3d177c955b41b6f8cbda05ba33d975
449b08 157 c81ec45f0440f5be7b9783e2359f752506b8f392d56370c6ed1a29e2adecd047
4021a9 248 8f00bbd2358293cdef49d605f85562dc292e5ce08afc0847bde6a4df8b6c023e
40237c 164 550f5c9d4338f29ed0f245d3e002164d7192e0989f7972e2f186919de36e5f3d
402534 132 ed709453f7c13b76910c4744178594a28c6072e655da3e32a6f5993634393f17
40289c 37 e6dbf78ab5a1a9a490b824c76ad73b19852eab498df198b628f479de2bf5d662
401fac 177 df81a9674cb720288e68cea9624e29924df5c0f9c93173ca009451eef608fe80
47f16c 160 3226b0d63e257089dd626e84606452b0481557af6f4d6773e532ad41a9b5578a
448d54 88 be219a1b75cecff46da50045fc5ea76abeef973e7331842c06e7a0669cce5456'''


def verify(archive):
    with ZipFile(archive) as z:
        b = z.read('online.exe')
    assert hashlib.sha256(b).hexdigest() == '571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc'
    pe = struct.unpack_from('<I', b, 60)[0]
    base = struct.unpack_from('<I', b, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', b, pe+20)[0]
    sections = [struct.unpack_from('<4I', b, first+40*i+8) for i in range(struct.unpack_from('<H', b, pe+6)[0])]
    _, rva, size, raw = sections[0]
    assert (base+rva, size, raw) == (0x401000, 0x7d800, 0x600)
    start, code = base+rva, b[raw:raw+size]

    def read(a, n):
        for _, v, length, off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos = off+a-base-v
                return b[pos:pos+n]
        raise ValueError(hex(a))

    def u32(a):
        return struct.unpack('<I', read(a, 4))[0]

    def literals(a):
        return [start+m.start() for m in re.finditer(re.escape(struct.pack('<I', a)), code)]

    def calls(a):
        return [start+i for i in range(len(code)-4) if code[i] == 0xe8 and start+i+5+struct.unpack_from('<i', code, i+1)[0] == a]

    for line in SPANS.splitlines():
        a, n, digest = line.split()
        assert hashlib.sha256(read(int(a, 16), int(n))).hexdigest() == digest, a
    assert len(set(KEYS)) == len(KEYS) == 95
    hits = []
    for key in KEYS:
        for m in re.finditer(re.escape(key.encode()+b'\0'), b):
            for _, v, length, off in sections:
                if off <= m.start() < off+length:
                    a = base+v+m.start()-off
                    if literals(a):
                        hits.append((key, a, literals(a)))
    assert hits == [('LANGUAGE', 0x47f323, [0x401a91])]
    for thunk, iat, expected in (
        (0x47df14,0x48c318,[0x449728,0x449824,0x44992d]),
        (0x47e094,0x48c418,[0x449779,0x449b26,0x449b80,0x449b9e]),
        (0x47de54,0x48c298,[0x4025a0]),
        (0x47e2c8,0x48c71c,[0x4028b8]),
    ):
        assert read(thunk,6) == b'\xff\x25'+struct.pack('<I',iat)
        assert literals(iat) == [thunk+2] and calls(thunk) == expected
    assert u32(0x448d08) == 0x448d54 and literals(0x448d08) == [0x401a37]
    for slot,target in ((0,0x4496e8),(4,0x449748),(0x4c,0x449b08),(0x50,0x449b5c),(0x54,0x449b8c)):
        assert u32(0x448d54+slot) == target
        assert literals(target) == [0x448d54+slot] and not calls(target)
    for target,sites in ((0x401a0c,[0x402719]),(0x401e0c,[0x4026ea]),(0x401924,[0x402771]),(0x401b44,[0x401a3b]),(0x402130,[0x402ad1,0x402adc]),(0x40289c,[0x40229c,0x4023ff])):
        assert calls(target) == sites
    assert read(u32(0x47f184),3) == b'AE\0'
    for i,key in enumerate(('J','AE','F','G','','CS','CT','')):
        a = 0x47f16c+20*i
        assert read(u32(a+4),len(key)+1) == key.encode()+b'\0'
        resource = ('Lang'+key+'.bin') if key else ''
        assert read(u32(a+8),len(resource)+1) == resource.encode()+b'\0'
    print('Launcher: 14 spans, 95-key pointer census, 4 API thunk/call censuses, INI class slots, 6 caller censuses, 8 language records PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
