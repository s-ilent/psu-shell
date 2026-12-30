"""Verify the offline INI reader census against the pinned reference ZIP."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import csv
import hashlib
from pathlib import Path
import struct
import sys
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1]))
from verify_settings_native import mapped, OFF_SHA


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)

    def u32(a):
        return struct.unpack('<I', read(a, 4))[0]

    def string(a):
        return read(a, 128).split(b'\0', 1)[0].decode('ascii')

    with (HERE / 'settings-coverage.tsv').open(newline='', encoding='utf-8') as f:
        rows = list(csv.DictReader(f, delimiter='\t'))
    with (HERE.parents[1] / 'settings/settings.tsv').open(encoding='utf-8') as f:
        schema = {(r[1], r[2]) for r in csv.reader(f, delimiter='\t') if r}
    keys = {(r['section'], r['key']) for r in rows}
    assert len(rows) == len(keys) == 95 and len(schema) == 74 and schema <= keys
    counts = {'int': 0, 'string': 0, 'table': 0}
    for r in rows:
        section, key, kind = r['section'], r['key'], r['reader_kind']
        a, dest = int(r['api_call_va'], 16), int(r['destination_va'], 16)
        default = r['missing_default']
        assert (r['editor_exposed'] == 'yes') == ((section, key) in schema)
        counts[kind] += 1
        if kind == 'table':
            assert a == 0x4BBDDA and read(a, 2) == b'\xff\xd3'
            assert string(0x8AF0A0) == section
            assert string(u32(dest + 12)) == key
            code = u32(dest + 8)
            names = [string(u32(t + 4)) for t in range(0x8870F8, 0x8870F8 + 120 * 8, 8) if u32(t) == code]
            assert names and names[0] == default, r
            continue
        assert read(a - 10, 1) == read(a - 5, 1) == b'\x68'
        assert string(u32(a - 4)) == section and string(u32(a - 9)) == key
        if kind == 'int':
            assert read(a, 7) == bytes.fromhex('ff15dc318500a3')
            assert u32(a + 7) == dest
            if read(a - 12, 1) == b'\x6a':
                value = read(a - 11, 1)[0]
            else:
                assert read(a - 15, 1) == b'\x68'
                value = u32(a - 14)
            assert value == int(default), r
        else:
            assert read(a, 6) == bytes.fromhex('ff15e0308500')
            # Literal/default pointers precede the key in the ordinary path.
            if key in ('LANGUAGE', 'MEDIA_PATH', 'BUFFER_TYPE'):
                assert string(u32(a - 14)) == default
            if key not in ('BACKUP_PATH', 'LOG_PATH', 'SCREENSHOT_PATH', 'BUFFER_TYPE'):
                assert u32(a - 19) == dest
            elif key == 'BUFFER_TYPE':
                assert read(a + 6, 10) == bytes.fromhex('c705b0b1a60003000000')
    assert counts == {'int': 55, 'string': 9, 'table': 31}
    # The direct-call byte census is bounded to .text; the keyboard uses EBX.
    assert image[0x400:0x44FC00].count(bytes.fromhex('ff15dc318500')) == counts['int']
    assert image[0x400:0x44FC00].count(bytes.fromhex('ff15e0308500')) == counts['string']
    print('95 distinct offline INI keys: 74 editor entries, 21 additional; reader census PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
