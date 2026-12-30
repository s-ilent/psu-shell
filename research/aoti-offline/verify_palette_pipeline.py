"""Static anchors for AOTI's native palette/texture composition pipeline."""
import hashlib, struct, sys
from pathlib import Path

CALLS = {
    0x5cc630: '541717 542b3e 542c1a 542ca3',
    0x5cc790: '53daa7 53db3f 53e456 53e61c 53e6f8 53e884 53f17a 53f1e9 53f254 53f271 53f2e6 53f35f 53f3df',
    0x5cca00: '53db9f',
    0x5cca50: '53e85c 53f1c0 53f21f 53f234 53f4a5 53f4cc 53f4f7 53f601 53f625 53f6aa 53f6d6 53fc22 53fc4c 53fc8d 53fcb1 53fcfe 53fd22',
    0x5ccaa0: '53fda8',
    0x5ccbb0: '53f9d1 53fa11 53fa74 53fb3d 540030 5400e5 540179 54023b 5402d0 540345 540685 540715 540789 540850',
    0x5cccb0: '53f535 53f63e 53f6f1 53f741 53fc65 53fcd6 53fd43 53fd93 53fe4f 53fec0 53ff08 5403d5 540473 5404e4 54052c',
}
SPANS = {
    0x543023: '8b8e000100003b8e5c010000740988554388554888554d',
    0x542ac3: 'be1300000039753c',
    0x542af0: '8a4c284084c974eb',
    0x542b0e: 'b917000000f3a5',
    0x542b31: '83c8ff',
    0x5416f1: 'f687880100000174acff8f8c01000079a4',
    0x541712: 'b801000000',
    0x54173a: '83e0fe898788010000',
    0x53ffce: '8b9d5c010000f7c30000ff7f74048bca8bd0',
    0x53fff3: '0fb6c7',
    0x5cc890: '8b0189040a',
    0x5cca34: 'f3a58bca83e103f3a4',
    0x5cca83: 'f3a58bc883e103f3a4',
    0x5ccae0: '8b388b3133f78b3981e6ffffff0033f78930',
    0x5ccc30: '0fb6020faf4424140101',
    0x5ccc82: '8b0fc1f9088808',
    0x5cc946: '0fb60a8b0c8f890e',
}

def verify(path):
    b = Path(path).read_bytes()
    assert hashlib.sha256(b).hexdigest() == '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
    p = struct.unpack_from('<I', b, 60)[0]
    n = struct.unpack_from('<H', b, p+6)[0]
    opt = struct.unpack_from('<H', b, p+20)[0]
    base = struct.unpack_from('<I', b, p+24+28)[0]
    sections = [struct.unpack_from('<4I', b, p+24+opt+i*40+8) for i in range(n)]
    def read(a, size):
        r = a-base
        for _, va, length, offset in sections:
            if va <= r and r+size <= va+length:
                return b[offset+r-va:offset+r-va+size]
        raise ValueError(hex(a))
    for a,h in SPANS.items():
        assert read(a,len(h)//2) == bytes.fromhex(h), hex(a)
    count = 0
    for target, sites in CALLS.items():
        for site in sites.split():
            a = int(site,16)
            op, rel = struct.unpack('<Bi',read(a,5))
            assert op == 0xe8 and a+5+rel == target, site
            count += 1
    assert struct.unpack('<6i',read(0x8b468c,24)) == (58,59,60,61,62,63)
    names = []
    for i in range(12):
        ptr,n,start,length = struct.unpack('<4I',read(0x88a738+16*i,16))
        group = []
        for key in struct.unpack('<'+'I'*n,read(ptr,4*n)):
            addr = struct.unpack('<I',read(0x99ebc8+key*4,4))[0]
            group.append(read(addr,80).split(b'\0')[0].decode('ascii'))
        names.extend(group)
        print(i,start,length,', '.join(group))
    assert len(names) == 78 and len(set(names)) == 78
    print(f'{count} direct calls, {len(SPANS)} spans, 78 resource names PASS')

if __name__ == '__main__':
    verify(sys.argv[1])
