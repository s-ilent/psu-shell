"""Create a separate offline EXE with original resolution slots restored and a custom final slot."""
import argparse
import hashlib
from pathlib import Path
import struct

ORIGINAL_SHA256 = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
TABLE = 0x45892c
ORIGINAL = (3840,2160,800,600,1024,768,3840,2160,1280,1024,3840,2160)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('input', type=Path)
    p.add_argument('output', type=Path)
    p.add_argument('width', type=int)
    p.add_argument('height', type=int)
    a = p.parse_args()
    if not (640 <= a.width <= 8192 and 480 <= a.height <= 8192):
        p.error('dimensions outside experimental bounds')
    data = bytearray(a.input.read_bytes())
    if hashlib.sha256(data).hexdigest() != ORIGINAL_SHA256:
        p.error('not the original supplied offline executable; refusing to patch')
    if struct.unpack_from('<12I', data, TABLE) != ORIGINAL:
        p.error('unexpected resolution table')
    struct.pack_into('<12I', data, TABLE, 640,480,800,600,1024,768,1280,960,1280,1024,a.width,a.height)
    with a.output.open('xb') as f:
        f.write(data)
    print(f'Created {a.output}; select the original 1280x720 mode (slot 5).')


if __name__ == '__main__':
    main()
