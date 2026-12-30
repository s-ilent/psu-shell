"""Round-trip the actual offline compressor through the native C tile decoder.

Synthetic data only: no licensed font or original game assets required.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import random
import struct
import subprocess
import sys

root = Path(__file__).resolve().parent
sys.path.insert(0, str(root / 'tools'))
from compress_font_sdf import SIZE, TILE, compress

with TemporaryDirectory() as tmp:
    p = Path(tmp)
    raw, packed, repeat = (p / name for name in ('v3.sdf', 'v4.sdf', 'repeat.sdf'))
    n = 128
    rng = random.Random(0x50535534)
    with raw.open('wb') as f:
        f.write(struct.pack('<8sII', b'PSUSDF3\0', n, SIZE))
        for i in range(n):
            f.write(struct.pack('>BBHI', 0, 8, i + 33, i) + bytes(24))
        for i in range(n):
            if i % 3 == 0:
                f.write(bytes([i]) * SIZE)
            elif i % 3 == 1:
                f.write(bytes((x * 17 + y * 3 + i) & 255 for y in range(TILE) for x in range(TILE)))
            else:
                f.write(bytes(rng.randrange(256) for _ in range(SIZE)))
    assert compress(raw, packed)[0] == n
    compress(raw, repeat)
    data = packed.read_bytes()
    assert data == repeat.read_bytes()
    offsets = struct.unpack_from(f'<{n+1}I', data, 16 + n * 32)
    sizes = [b - a for a, b in zip(offsets, offsets[1:])]
    assert any(s == SIZE for s in sizes) and any(0 < s < SIZE for s in sizes)
    subprocess.run([sys.executable, str(root / 'test_font_sdf_compressed.py'), str(raw), str(packed)], check=True)
    print(f'{n} synthetic production converter tiles, deterministic output, raw and compressed blocks PASS')
