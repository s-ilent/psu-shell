"""Read-only receipts for native presentation parameters and CreateDevice."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import hashlib
from pathlib import Path
import sys
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from verify_settings_native import mapped, OFF_SHA


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    receipts = {
        0x75F151: '6a 20 e8 5c f0 09 00 a3 f0 be a6 00',
        0x7FE1B4: 'ff 25 44 34 85 00',
        0x75F1A8: 'c7 05 74 c7 a6 00 f8 be a6 00',
        0x75F1D1: '6a 38 6a 00 68 f8 be a6 00 e8 e1 cd 08 00',
        0x75F1ED: '8b 91 34 06 00 00 89 15 f8 c7 a6 00',
        0x75F1F9: '8b 45 08 8b 48 18 83 e1 01 0f 84 8a 01 00 00',
        0x75F208: 'c7 05 18 bf a6 00 01 00 00 00',
        0x75F392: 'c7 05 18 bf a6 00 00 00 00 00',
        0x75F218: '89 15 f8 be a6 00',
        0x75F223: 'a3 fc be a6 00',
        0x75F3A2: '89 15 f8 be a6 00',
        0x75F3AD: 'a3 fc be a6 00',
        0x75FD52: 'e8 d9 87 ff ff 89 45 fc 8b 45 fc 8b 88 3c 06 00 00 83 e1 08 74 0c c7 05 2c bf a6 00 00 00 00 00 eb 0a c7 05 2c bf a6 00 00 00 00 80',
        0x75FD7E: '68 60 c7 a6 00 68 f8 be a6 00 8b 55 0c 52 a1 6c c7 a6 00 50 8b 4d 08 51 8b 15 f4 be a6 00 52 a1 f0 be a6 00 8b 08 8b 15 f0 be a6 00 52 ff 51 40',
        0x75926A: 'a1 f0 b0 a6 00 f7 d8 1b c0 83 e0 10 a3 f0 b0 a6 00',
        0x75F252: '6a 0c 8b 55 d4 52 ff 15 70 30 85 00',
        0x75F275: '83 7d c8 10 74 0b 83 7d c8 20 74 6b',
        0x75F2B2: 'c7 05 00 bf a6 00 18 00 00 00',
        0x75F2D5: 'c7 05 00 bf a6 00 17 00 00 00',
        0x75F318: 'c7 05 00 bf a6 00 15 00 00 00',
        0x75F33B: 'c7 05 00 bf a6 00 16 00 00 00',
        0x75F3B2: '8b 4d f4 89 0d 00 bf a6 00',
        0x75F403: 'c7 05 08 bf a6 00 00 00 00 00 c7 05 0c bf a6 00 00 00 00 00',
        0x75F779: 'c7 45 a4 16 00 00 00 c7 45 a8 18 00 00 00 c7 45 ac 17 00 00 00 c7 45 b0 03 00 00 00',
    }
    for va, code in receipts.items():
        expected = bytes.fromhex(code)
        assert read(va, len(expected)) == expected, hex(va)
    print(f'Presentation: {len(receipts)} native instruction receipts PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
