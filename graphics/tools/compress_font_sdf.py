#!/usr/bin/env python3
"""Lossless PSUSDF3 -> PSUSDF4 conversion, independently seekable LZ4 tiles."""
import argparse
import struct
import zlib
from pathlib import Path
import lz4.block

TILE=112
SIZE=TILE*TILE
MAX_KEYS=20000

def encode_tile(tile):
    delta=tile[:TILE]+bytes((a-b)&255 for a,b in zip(tile[TILE:],tile))
    compressed=lz4.block.compress(delta,mode='high_compression',compression=9,store_size=False)
    return compressed if len(compressed)<SIZE else tile

def compress(source, output):
    source,output=Path(source),Path(output)
    if source.resolve()==output.resolve():raise ValueError('choose a separate output')
    with source.open('rb') as f:
        magic,n,size=struct.unpack('<8sII',f.read(16))
        if magic!=b'PSUSDF3\0' or not 0<n<=MAX_KEYS or size!=SIZE or source.stat().st_size!=16+n*(32+SIZE):raise ValueError('invalid PSUSDF3 input')
        keys=f.read(n*32)
        if any(keys[i:i+32]>=keys[i+32:i+64] for i in range(0,len(keys)-32,32)):raise ValueError('unsorted or duplicate keys')
        offsets=[0];checks=[]
        tmp=output.with_name(output.name+'.tmp')
        try:
            with tmp.open('wb') as out:
                out.write(struct.pack('<8sII',b'PSUSDF4\0',n,SIZE));out.write(keys);out.seek(4*(2*n+1),1)
                for _ in range(n):
                    tile=f.read(SIZE);block=encode_tile(tile);out.write(block);offsets.append(offsets[-1]+len(block));checks.append(zlib.crc32(tile))
                out.seek(16+n*32);out.write(struct.pack(f'<{n+1}I',*offsets));out.write(struct.pack(f'<{n}I',*checks))
            tmp.replace(output)
        finally:
            if tmp.exists():tmp.unlink()
    return n,source.stat().st_size,output.stat().st_size

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('source');p.add_argument('output');a=p.parse_args();print(compress(a.source,a.output))
