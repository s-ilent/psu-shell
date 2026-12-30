#!/usr/bin/env python3
"""Synthetic archive fixtures; no original font contents."""
import struct
from extract_nbl import NblCipher, extract, prs


def fixture():
    # A minimal valid uncompressed three-member archive, with padding.
    data = bytearray(0x1000)
    key = 0x12345678
    cipher = NblCipher(key)
    struct.pack_into('<4sHH6I',data,0,b'NMLL',2,34,0x150,3,24,0,0,key)
    values = {'sega.bin':b'abc', 'segafon.bin':b'defghijk', 'sjis2uni.bin':b'lmnop'}
    payload = bytearray(24)
    for i,(name,body) in enumerate(values.items()):
        off = 0x30+i*0x60
        data[off:off+4]=b'STD\0'
        loc = i*8
        payload[loc:loc+len(body)] = body
        h = struct.pack('<32s4I',name.encode(),loc,len(body),0,0)
        data[off+16:off+64] = cipher.transform(h,True)
    data[0x800:0x818]=cipher.transform(payload,True)
    return data, values, cipher


def main():
    data, values, cipher = fixture()
    assert extract(data)==values
    count=1
    for n in range(64):
        x=bytes((i*73+n)%256 for i in range(n))
        assert cipher.transform(cipher.transform(x,True))==x
        count+=1
    # Known PRS commands with independently specified control bits:
    # 1 literal A, 1 literal B, 0/0 short copy length2 offset-2, 0/1 stop.
    assert prs(b'\x83AB\xfe\0\0',4)==b'ABAB';count+=1
    # 1 literal A, 0/1 long copy length3 offset-1 (0xfff9), 0/1 stop.
    assert prs(b'\x15A\xf9\xff\0\0',4)==b'AAAA';count+=1
    for raw,expected in [(b'\x00\xff',2),(b'\x01',1),(b'\x02\0\0',1),(b'\x02\0\0\xff',0),(b'\x01A',0)]:
        try: prs(raw,expected)
        except ValueError:count+=1
        else:raise AssertionError('invalid PRS accepted')
    # Header mutation, truncation, member overlap, unknown name, nonzero pointers.
    bad=[]
    for offset in (0,4,6,8,12,24,0x20,0x30):
        m=bytearray(data);m[offset]^=1;bad.append(m)
    bad.append(data[:-1]);bad.append(data+b'\0')
    for name,pos,n,ptr in [('sega.bin',0,1,0),('x.bin',8,8,0),('segafon.bin',2,8,0),('segafon.bin',8,8,1),('segafon.bin',24,8,0)]:
        m=bytearray(data);m[0xa0:0xd0]=cipher.transform(struct.pack('<32s4I',name.encode(),pos,n,ptr,0),True);bad.append(m)
    for m in bad:
        try:extract(m)
        except ValueError:count+=1
        else:raise AssertionError('invalid archive accepted')
    print(count,'cipher roundtrip, PRS and archive checks PASS')


if __name__=='__main__':main()
