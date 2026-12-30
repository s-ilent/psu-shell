"""Verify private-use keys in the previously audited extracted font members."""
import hashlib
import struct
import sys
from pathlib import Path


def verify(folder):
    hashes = {
        'sega.bin': 'bec378030b9621b06e7d0059e41c094d6b97fb67fe0f33087d0d65ba70f9a0e4',
        'segafon.bin': '3ab413fdf89c974b21b665738d382d6332103e704d0a8d65cfd90d5dd239f729',
        'sjis2uni.bin': '5f9b7360582c2c58d62852a319e6a895c42c4245cbda68c7d110afc86224085b',
    }
    members = {name: (folder / name).read_bytes() for name in hashes}
    for name, data in members.items():
        assert hashlib.sha256(data).hexdigest() == hashes[name], name
    rows = list(struct.iter_unpack('>HB', members['sega.bin']))
    assert len(rows) == 8312 and len(members['segafon.bin']) == 64 * len(rows)
    assert all(a[0] < b[0] for a, b in zip(rows, rows[1:]))
    private = [(i, k, w) for i, (k, w) in enumerate(rows) if 0xe000 <= k <= 0xf8ff]
    keys = [k for _, k, _ in private]
    assert keys == [k for k in range(0xe000, 0xe080) if k != 0xe07d]
    assert [i for i, _, _ in private] == list(range(7965, 8092))
    assert all(w == 16 for _, _, w in private)
    assert rows[0x276] == (0x25a0, 16)
    bitmap = members['segafon.bin']
    for i, k, _ in private:
        peak = max((v >> s) & 3 for v in bitmap[i*64:(i+1)*64] for s in (6, 4, 2, 0))
        assert peak == (2 if k == 0xe07c else 3)
    mapping = list(struct.iter_unpack('<HH', members['sjis2uni.bin']))
    assert len(mapping) == 7037
    assert not any(0xe000 <= target <= 0xf8ff for _, target in mapping)
    assert not any(0xf480 <= k <= 0xf5ff for pair in mapping for k in pair)
    print('PASS: 8312 glyphs, 127 private-use keys, 7037 mapping records; no F480-F5FF glyphs')


if __name__ == '__main__':
    verify(Path(sys.argv[1]))
