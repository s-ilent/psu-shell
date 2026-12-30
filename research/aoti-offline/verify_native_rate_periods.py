"""Offline fixed-120 period repair candidates. Never modifies the game.
Produces checked write-span/stub receipts; no patch installation.
"""
import hashlib
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
RATE = 0x9a3830
# (conversion call, displaced instruction start, numerator, signed byte divisor)
PERIODS = (
    (0x417730,0x417735,360,False),
    (0x5c3541,0x5c3546,12,True),
    (0x5c356e,0x5c3573,6,True),
    (0x5c35d5,0x5c35da,12,True),
    (0x5c38f1,0x5c38f6,12,True),
    (0x5c391e,0x5c3923,6,True),
    (0x5c3985,0x5c398a,12,True),
    (0x64e205,0x64e20a,60,False),
    (0x64e29d,0x64e2a2,60,False),
    (0x64f934,0x64f939,60,False),
    (0x64fa49,0x64fa4e,60,False),
)
# Native setter call sites: classify argument provenance, not inferred mode names.
SELECTED = (0x47201c,0x4775b5,0x477c40,0x4b498d,0x5e5deb,0x5ebf5e,
            0x5ece6b,0x5ed09d,0x5f15df,0x5feacc,0x64e3b3,0x6ab6db)
FORCED = {0x46d99c:60,0x472213:60,0x477503:60,0x4b3f16:30,
          0x5e5d94:60,0x5e5d9f:30,0x5e5daa:20,0x5e5db5:15,0x5ec12e:30,
          0x5ec4ba:30,0x5ed3f3:30,0x5f1580:60,0x5fe97b:30,0x64ee48:60,0x6ab5ed:60}
SPANS = (
    (0x477c30,27,'37721d2676ce5588d54696bc071074621bd8d1aaed7c5383fdfbc3b48fb20f58'),
    (0x477076,5,'86a8adc5fa4f56f80616d333f2c961c56827150e7d15de29b63a1f02b3925f63'),
    (0x477500,194,'24dcf1a82e1c8511f80e1555de69394a1e9c6172ff61568fe6fa273acf0cbe49'),
    (0x4778af,51,'873a09c62a4cb94321b3e50bf7a972fa7d1a983a2190aecd36cfd60ff57958c7'),
    (0x5ed71c,134,'ad38b29c1c52a572cd3fc661e01ef759c2766a7369c03e64d376749b00be7261'),
    (0x7eb44c,117,'5333b186c02836974c6f792303aeb2c00d856316b93ccbbe65f51def6ae661b4'),
    (0x75b460,20,'24791a0b09385057aa412c0c8e2b3108aff43eb6293d4badd22e6acece06dd91'),
    (0x75b480,16,'9a6f7df56b9665a5932925900ba3b29ca8de1ae2e69bc492b76c4265cfca516c'),
    (0x75b4c0,23,'904dcd33575f4b51e4a6aaf7f2c1c9cb187a27a995ebd013c671b1fd466da548'),
    (0x4176d0,118,'8937975ab74dce07aa8fe271fc5bfe6738f8ab3b15aa34b4b98ae5f6edc08ff7'),
    (0x5c3522,208,'282bb7c749307ad734a65b12e6d7f9aab1f46663331d32f79b370a00eb0e4707'),
    (0x5c38d2,208,'5006c1e1d3bfbbe65fd5bfba29f97b2f1ca9796659f12c348c57974c30ad9b0b'),
    (0x64e1ff,277,'b6084743872cadb9a1a4d60137e838512b52807ca8e597d944f5ff6d154d82b3'),
    (0x64f91c,41,'db23d0574f62130fe8538f67bfc793c0bddf8a232c8132485cd7900b7469d505'),
    (0x64fa41,36,'59c996c8f6edb496b750a2dc296262168bdc6f0c6a8f21e5424db1bb54eb82aa'),
)


def original(n, narrow):
    return (b'\x0f\xbe\xc8' if narrow else b'\x8b\xc8') + b'\xb8' + struct.pack('<I',n) + b'\x99\xf7\xf9'


def candidate(n, narrow, rate_address=RATE):
    # Exact register convention: ECX is original converted divisor, EAX quotient,
    # EDX remainder. IDIV leaves arithmetic flags undefined. Keep x87/SSE and
    # all other registers untouched; no global write, no native call, plain RET.
    orig = original(n,narrow)
    prefix = orig[:-8]
    # Only substitute the missing fraction if ECX == 0 and game rate == 120.
    # Absolute disp32 via SIB is equivalent in x86 and x86-64 test mode.
    special = b'\xb8' + struct.pack('<I',2*n) + b'\xba\x00\x00\x00\x00\xc3'
    rate_check = b'\x83\x3c\x25' + struct.pack('<I',rate_address) + b'\x78\x75' + bytes([len(special)])
    return prefix + b'\x85\xc9\x75' + bytes([len(rate_check)+len(special)]) + rate_check + special + orig[len(prefix):] + b'\xc3'


def patch(site, target, n, narrow):
    # CALL with trailing NOPs; the displaced instructions use no stack operands.
    # This is a candidate receipt only, never written to the executable.
    size = len(original(n,narrow))
    return b'\xe8' + struct.pack('<I',(target-site-5)&0xffffffff) + b'\x90'*(size-5)


def verify(path):
    with ZipFile(path) as z:
        data = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest() == SHA
    def read(va,n):
        assert 0x401000 <= va and va+n <= 0x850800
        start = va-0x401000+0x400
        return data[start:start+n]
    for va,n,h in SPANS:
        assert hashlib.sha256(read(va,n)).hexdigest() == h,hex(va)
    with tempfile.TemporaryDirectory() as d:
        exe = Path(d)/'off.exe'
        exe.write_bytes(data)
        asm = subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(exe)],text=True)
    rows = [(int(m[1],16),m[2]) for line in asm.splitlines() if (m:=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',line))]
    indexes = {va:i for i,(va,_) in enumerate(rows)}
    found_setters = tuple(va for va,s in rows if s=='call   0x46e630')
    assert found_setters == tuple(sorted((*SELECTED,*FORCED)))
    for va in SELECTED:
        i=indexes[va]
        assert any(s=='call   0x46d910' for _,s in rows[i-5:i]) and any(s=='push   eax' for _,s in rows[i-3:i])
    for va,n in FORCED.items():
        i=indexes[va]
        assert any(s==f'push   0x{n:x}' for _,s in rows[i-5:i]),hex(va)
    writers = [va for va,s in rows if re.match(r'mov\s+(?:DWORD PTR )?ds:0x9a3830,',s)]
    assert writers == [0x46e638,0x5ed761]
    # Match immediate conversion-to-divisor shapes; no claim about indirect or
    # nonlocal dataflow. The earlier 15-instruction scan included one false
    # positive (58ECBB divides by immediate 360, not the converted delta).
    found=[]
    for i,(va,s) in enumerate(rows):
        if s!='call   0x7eb44c' or i+4>=len(rows): continue
        seq=[x[1] for x in rows[i+1:i+5]]
        if seq[0] not in ('mov    ecx,eax','movsx  ecx,al') or seq[2:]!=['cdq','idiv   ecx']: continue
        m=re.fullmatch(r'mov\s+eax,0x([0-9a-f]+)',seq[1])
        if not m: continue
        if not any(s=='fld    DWORD PTR ds:0x9a3834' for _,s in rows[max(0,i-14):i]): continue
        found.append((va,rows[i+1][0],int(m[1],16),seq[0].startswith('movsx')))
    assert tuple(found)==PERIODS,found
    print('site\tlength\tcontinuation\tnumerator\tnarrow\toriginal\tcandidate_stub')
    # Unique direct jump/call targets must not enter a displaced interior.
    targets = {int(m[1],16) for _,s in rows if (m:=re.match(r'^(?:j\w+|call)\s+0x([0-9a-f]+)$',s))}
    for call,site,n,narrow in PERIODS:
        old=original(n,narrow)
        assert read(site,len(old))==old
        op,rel=struct.unpack('<Bi',read(call,5))
        assert op==0xe8 and call+5+rel==0x7eb44c
        assert not any(site < target < site+len(old) for target in targets)
        assert site+len(old) in indexes
        p=patch(site,0x10000000,n,narrow)
        assert len(p)==len(old) and (site+5+struct.unpack_from('<I',p,1)[0])&0xffffffff==0x10000000
        print(f'0x{site:08X}\t{len(old)}\t0x{site+len(old):08X}\t{n}\t{int(narrow)}\t{old.hex()}\t{candidate(n,narrow).hex()}')
    print(f'{len(SPANS)} spans; {len(SELECTED)} selected-rate + {len(FORCED)} forced-rate calls; {len(writers)} integer-rate writes; {len(PERIODS)} zero-divisor candidates PASS',file=sys.stderr)

if __name__ == '__main__':
    verify(sys.argv[1])
