"""Read-only AOTI offline DirectSound8 and native 3D audio receipts."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import hashlib
from pathlib import Path
import struct
import sys
import uuid
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from verify_settings_native import mapped, OFF_SHA

SPANS = '''device_start 00774eb5 14 2ccdc1dca9b0bdc097d6b7da14a93795b4a36521a8cfe7923f077ab14a94e810
device_release 007750c0 116 7aa4754a55878ca795fc597b195b45a39764d469eae8798b86182749a1bf1d8d
speaker_map 00775160 127 0794be63c152b8a46da3c3454646f6c859ca091be3239102941e5c9af61e446e
init_3d_gate 00776346 62 e77a021914e21efa9cdd9b902f456f497f87ee82834e0aee48cd9dd689168444
init_3d_copy 007cd228 15 fd9718e77beed1985d4e70ac05f38645d0a2a032d27b120f825ed97f3fae3de4
create_3d_query 007cf1ba 159 86b662d7ef0b89edb8a3d5cc74d26170b24a03f0a38ecf7c3e6ebc2e0e08e68c
voice_bank 007cf071 59 aa6b22f10dd5a03cd16c39ab8c24ba2a15fa9db8f69130a3ae0648b0cf9104c7
voice_release 007cf0e0 93 d9ee5c6b406823b2b3e04b45557a605e0f240ed21f87523a6a22f21db6e792e8
set_all_wrapper 007cfdf0 209 ac50629dc178d2180ceeee65a42afd25d3958234425bf6ba5da799bce0f8d7ef
set_pos_wrapper 007cfed0 253 39aaa9fe17b85d0d3c816c8bc30770b7ebcea2e569aef2faec9bbcb9b82186be
game_parameters 007765e6 173 3c1f0b84e5b3df9128a30f6c49390dadfac0b189e886366ee5019b5812a7244b
angle_to_pos 007d033d 43 41aab8bb8348ad00efe9c4b26b3e228573ca9abf6a44f61af3d6313a6e5346bc
pos_reset 007d08fa 55 4a803f86b2cdc16282e0b2e4d43d8dc1f8c72d04133f9c634704afeb203fa386
play_3d_branch 007d3731 63 db9ed8d3877733ac2503d81765b07ee9e8717ce27260cd52e4a8771536622859
timer_init 007ceeb7 31 06f9b48e3bc9a6f2d5363f30db83708881fe2477a9bf064949d52e05d48c0489
timer_cb 007cede0 8 4d7de488bc2d341d8dac4b22e254493fd1a681a9b6d791dcbff896dd2aaa4500'''
CALLS = [(0x760ed9, 0x774ea0), (0x760fdd, 0x7750c0),
         (0x774ebe, 0x7ffcb0), (0x774f64, 0x775160),
         (0x776680, 0x7cfdf0), (0x7d0363, 0x7cfed0),
         (0x7d0929, 0x7cfed0), (0x7d0756, 0x7cf140),
         (0x7d358d, 0x7cf140), (0x7cede0, 0x7ce5e0)]
NEGATIVE_GUIDS = {
    '3D listener': '279afa84-4981-11ce-a521-0020af0be560',
    'IKsPropertySet': '31efac30-515c-11d0-a9aa-00aa0061be93',
    'EAX1 listener': '4a4e6fc1-c341-11d1-b73a-444553540000',
    'EAX1 buffer': '4a4e6fc0-c341-11d1-b73a-444553540000',
    'EAX2 listener': '0306a6a8-b224-11d2-99e5-0000e8d8c722',
    'EAX2 buffer': '0306a6a7-b224-11d2-99e5-0000e8d8c722',
    'EAX3 listener': 'a8fa6882-b476-11d3-bdb9-00c0f02ddf87',
    'EAX3 buffer': 'a8fa6881-b476-11d3-bdb9-00c0f02ddf87',
}


def verify(archive):
    with ZipFile(archive) as z:
        data = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest() == OFF_SHA
    read = mapped(data)
    for line in SPANS.splitlines():
        name, va, n, sha = line.split()
        assert hashlib.sha256(read(int(va, 16), int(n))).hexdigest() == sha, name
    for site, target in CALLS:
        op, rel = struct.unpack('<Bi', read(site, 5))
        assert op == 0xe8 and site+5+rel == target, hex(site)
    # Verify the import itself, not merely its call thunk.
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    base = 0x400000
    directory = base + struct.unpack_from('<I', data, pe+24+104)[0]
    sound = []
    for i in range(256):
        lookup, _, _, name, iat = struct.unpack('<5I', read(directory+20*i, 20))
        if not name:
            break
        if read(base+name, 64).split(b'\0')[0].lower() == b'dsound.dll':
            sound.append((iat, struct.unpack('<2I', read(base+lookup, 8))))
    assert sound == [(0x453064, (0x8000000b, 0))]
    assert read(0x7ffcb0, 6) == bytes.fromhex('ff2564308500')
    assert uuid.UUID(bytes_le=read(0x86c75c, 16)) == uuid.UUID('279afa86-4981-11ce-a521-0020af0be560')
    for site, code in [(0x7cf236, 'ff12'), (0x7cfea4, 'ff5130'),
                       (0x7cffb0, 'ff514c'), (0x7d376d, 'ff5230'),
                       (0x774f4d, 'ff5220')]:
        assert read(site, len(bytes.fromhex(code))) == bytes.fromhex(code), hex(site)
    assert struct.unpack('<7I', read(0x7751c3, 28)) == (0x77518d, 0x775185, 0x775195, 0x77518d, 0x77519d, 0x7751a5, 0x7751ad)
    for name, guid in NEGATIVE_GUIDS.items():
        assert uuid.UUID(guid).bytes_le not in data, name
    print('Spatial audio: 16 spans, 10 calls, ordinal-11 import, 3D IID/slots, speaker table and 8 bounded negative GUID searches PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
