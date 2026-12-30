"""Read-only command matrix derived from pinned native dispatch tables.
This models return values, not native execution or side effects.
"""
import struct
import sys
from pathlib import Path
from zipfile import ZipFile
from collections import Counter
from verify_text_controls import PROFILES, verify


def matrix(data, profile):
    _, d, *_ = profile
    pe = struct.unpack_from('<I', data, 60)[0]
    base = struct.unpack_from('<I', data, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<4I', data, first+40*i+8) for i in range(struct.unpack_from('<H', data, pe+6)[0])]
    def read(a,n):
        for _,v,l,o in sections:
            if base+v <= a+d and a+d+n <= base+v+l:
                pos = o+a+d-base-v
                return data[pos:pos+n]
        raise ValueError(hex(a))
    def table(a,n):
        return [x-d for x, in struct.iter_unpack('<I', read(a,4*n))]
    def decoded(index, jump, returns):
        return [returns[jump[i]] for i in index]
    # Existing verifier pins complete classifier/interpreter bodies and selected tables.
    # Decode every byte-index and pointer table, including previously omitted entries.
    c_ret = {0x4b938b:3,0x4b93c1:2,0x4b93c7:0,0x4b93e5:1}
    i_ret = {0x4b94fa:3,0x4b95dc:2,0x4b953a:1,0x4b9600:1,
             0x4b9547:-1,0x4b954d:-2,0x4b9572:-3,0x4b957a:-4,
             0x4b9582:-5,0x4b958a:-6,0x4b9592:1,0x4b95aa:1,
             0x4b95c3:1,0x4b95e4:0}
    c = [0]*65536
    r = [0]*65536
    for out in (c,r): out[0xf480:0xf600] = [1]*384
    c[0xf700:0xf704] = decoded(range(4),table(0x4b93ec,4),c_ret)
    c[0xf705] = 2
    c[0xf800:0xf813] = decoded(read(0x4b9404,19),table(0x4b93fc,2),c_ret)
    c[0xf813:0xf815] = [1,1]
    c[0xf815:0xf891] = decoded(read(0x4b9424,124),table(0x4b9418,3),c_ret)
    r[0xf700:0xf704] = decoded(range(4),table(0x4b9608,4),i_ret)
    r[0xf705] = 2
    r[0xf800:0xf80e] = decoded(read(0x4b9620,14),table(0x4b9618,2),i_ret)
    r[0xf80f] = 1
    r[0xf811:0xf817] = decoded(range(6),table(0x4b9630,6),i_ret)
    r[0xf817:0xf819] = [1,1]
    r[0xf81c:0xf891] = decoded(read(0x4b9670,117),table(0x4b9648,10),i_ret)
    # Check the exact disagreement set. Negative interpreter results are layout signals,
    # which the separate state helper converts to a consumed count of one.
    normalized = [1 if x<0 else x for x in r]
    mismatches = [(k,c[k],r[k]) for k in range(65536) if c[k]!=normalized[k]]
    assert mismatches == [(0xf840,0,1),(0xf850,0,1),
                          (0xf860,0,1),(0xf870,0,1)]
    print('Classifier:',dict(sorted(Counter(c).items())))
    print('Interpreter:',dict(sorted(Counter(r).items())))
    print('Disagreements:',[(hex(k),a,b) for k,a,b in mismatches])
    return c,r


if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe'); on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    result=[]
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES):
        verify(data,p)
        result.append(matrix(data,p))
    assert result[0]==result[1]==result[2]
    print('PASS: identical modeled return matrices for 65536 WORD values in three profiles')
