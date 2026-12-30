#!/usr/bin/env python3
"""Pinned three-build native camera aspect receipts; read-only."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parent/'aoti-offline'))
from extract_rtti import PE

HASHES = ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',
          '7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',
          'e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda')
CONSTANTS = '''8869d4 86f4cc 89d4f4 abaaaa3f
8869d8 86f4d0 89d4f8 398ee33f
909b10 8f3530 92a178 aaaaaa3f
909ab0 8f34d0 92a118 db0fc938'''
THUNKS = ((0x73f118, 'ff256c348500'), (0x73b368, 'ff2548f48300'), (0x768d38, 'ff2548d48600'))


def require(ok, why):
    if not ok:
        raise ValueError(why)


def receipts():
    rows = []
    for line in (ROOT/'scene_camera_receipts.txt').read_text().splitlines():
        kind, *v = line.split()
        if kind == 'BODY':
            name, n, *vas, digest = v
            rows.append((name, int(n,16), [int(x,16) for x in vas], digest, []))
        else:
            rows[-1][4].append((kind, *[int(x,16) for x in v]))
    require(len(rows)==12, 'receipt count')
    return rows


def verify(pe, row, i):
    name,n,vas,digest,ops = row
    va=vas[i];data=bytearray(pe.read(va,n));used=set()
    for kind,offset,*values in ops:
        require(offset+4<=n and not used.intersection(range(offset,offset+4)), name+' operand range')
        used.update(range(offset,offset+4))
        if kind=='C':
            require(offset>0 and data[offset-1]==0xe8, name+' call opcode')
            actual=va+offset+4+struct.unpack_from('<i',data,offset)[0]
        else:
            require(kind=='A', name+' kind')
            actual=struct.unpack_from('<I',data,offset)[0]
        require(actual==values[i], name+' operand')
        data[offset:offset+4]=bytes(4)
    require(sha256(data).hexdigest()==digest,name+' body')
    return bytes(data)


class Mutation:
    def __init__(self,pe,address):self.pe,self.address=pe,address
    def read(self,va,n):
        data=bytearray(self.pe.read(va,n));offset=self.address-va
        if 0<=offset<n:data[offset]^=1
        return bytes(data)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('offline','online','psuc'):p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--mutate',action='store_true');a=p.parse_args()
    pes=[PE(a.offline),PE(a.online),PE(a.psuc)]
    for pe,h in zip(pes,HASHES):require(sha256(pe.data).hexdigest()==h,'pinned executable identity')
    rows=receipts()
    for row in rows:
        v=[verify(pe,row,i) for i,pe in enumerate(pes)]
        require(v[0]==v[1]==v[2],row[0])
    for line in CONSTANTS.splitlines():
        *vas,h=line.split()
        for pe,va in zip(pes,vas):require(pe.read(int(va,16),4)==bytes.fromhex(h),'float constant')
    for pe,(va,h) in zip(pes,THUNKS):require(pe.read(va,6)==bytes.fromhex(h),'perspective import thunk')
    print(f'PASS: {len(rows)} exact normalized spans, {sum(r[1] for r in rows)} bytes/build, {sum(len(r[4]) for r in rows)} operand triples, four constant triples and three thunks')
    if a.mutate:
        count=0
        for row in rows:
            for i,pe in enumerate(pes):
                for va in range(row[2][i],row[2][i]+row[1]):
                    try:verify(Mutation(pe,va),row,i)
                    except ValueError:count+=1
                    else:raise RuntimeError(f'accepted mutation {va:x}')
                verify(pe,row,i)
        print(f'PASS: {count} individual code-span byte mutations rejected; clean retry accepted')


if __name__=='__main__':main()
