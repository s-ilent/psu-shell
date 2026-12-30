"""Reference model after GetPrivateProfileIntA, not an INI parser."""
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

KEYS = ('BUTTON_A BUTTON_B BUTTON_X BUTTON_Y BUTTON_L1 BUTTON_R1 BUTTON_L2 '
        'BUTTON_R2 BUTTON_L3 BUTTON_R3 BUTTON_SELECT BUTTON_START BUTTON_U '
        'BUTTON_R BUTTON_D BUTTON_L BUTTON_NOT_USE_1 BUTTON_NOT_USE_2 '
        'BUTTON_NOT_USE_3 BUTTON_NOT_USE_4 STICK2_INPUT_X STICK2_INPUT_Y').split()
DEFAULTS = (1,2,3,4,5,6,7,8,9,10,0,12,0,0,0,0,0,0,0,0,0,0)
MASKS = (1,2,4,8,16,32,256,512,1024,2048,64,128,
         0x10000000,0x80000000,0x20000000,0x40000000,0,0,0,0)


def model(overrides):
    """Inputs are numeric API results; missing keys use native defaults."""
    assert not set(overrides)-set(KEYS)
    values = [overrides.get(k,d) for k,d in zip(KEYS,DEFAULTS)]
    owners, masks, collisions = [None]*28, [0]*28, []
    for key, value, mask in zip(KEYS, values, MASKS):
        if not 1 <= value <= 28:
            continue
        i = value-1
        if owners[i] is not None:
            collisions.append((value,owners[i],key))
        owners[i], masks[i] = key, mask
    axes = tuple(v if -8 <= v <= 8 else 0 for v in values[20:])
    return owners,masks,collisions,axes


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    for a,n,digest in [(0x778740,188,'6d0842c6bd560a896116b1354aa4bef8fa11ca97f2c2f81d0878485959bd2833'),
                       (0x778800,110,'658eff664d6f630debba79166d0eab00e7f20e18e09b4a66760ff52a40ce2dcf')]:
        assert hashlib.sha256(read(a,n)).hexdigest() == digest
    assert struct.unpack('<20I',read(0x85a4c0,80)) == MASKS
    pe = struct.unpack_from('<I',image,60)[0]
    s = pe+24+struct.unpack_from('<H',image,pe+20)[0]
    assert image[s:s+8] == b'.text\0\0\0'
    _,rva,n,raw = struct.unpack_from('<4I',image,s+8)
    base = struct.unpack_from('<I',image,pe+24+28)[0]+rva
    for i,(key,default) in enumerate(zip(KEYS,DEFAULTS)):
        call = 0x758b05+0x1b*i
        dest = 0xa6b100+4*i
        code = read(call-12,23)
        assert code[:3] == bytes((0x6a,default,0x68))
        assert code[7:19] == bytes.fromhex('68248f8500ff15dc318500a3')
        assert read(struct.unpack_from('<I',code,3)[0],len(key)+1) == key.encode()+b'\0'
        assert struct.unpack_from('<I',code,19)[0] == dest
        hits = [base+m.start() for m in re.finditer(re.escape(struct.pack('<I',dest)),image[raw:raw+n])]
        assert hits == [call+7]
    assert read(0x858f24,9) == b'gamepad1\0'
    o,m,c,a = model({})
    assert not c and m[:4] == [1,2,4,8] and a == (0,0)
    o,m,c,a = model({'BUTTON_NOT_USE_1':1})
    assert m[0] == 0 and c == [(1,'BUTTON_A','BUTTON_NOT_USE_1')]
    o,m,c,a = model({'BUTTON_SELECT':2})
    assert m[1] == 64 and c == [(2,'BUTTON_B','BUTTON_SELECT')]
    o,m,c,a = model({'BUTTON_A':3})
    assert m[2] == 4 and c == [(3,'BUTTON_A','BUTTON_X')]
    o,m,c,a = model({'BUTTON_A':28,'BUTTON_B':29,'BUTTON_X':-1,'STICK2_INPUT_X':-8,'STICK2_INPUT_Y':9})
    assert m[27] == 1 and 2 not in m and 4 not in m and a == (-8,0)
    o,m,c,a = model({'BUTTON_A':0,'BUTTON_B':0,'STICK2_INPUT_X':8,'STICK2_INPUT_Y':-9})
    assert 1 not in m and 2 not in m and a == (8,0) and not c
    print('Native legacy values: 22 exact readers/defaults/destinations, 22 bounded literal scans, 2 mapping spans, 20 masks, 6 numeric model cases PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
