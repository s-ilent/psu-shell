#!/usr/bin/env python3
"""Compare the decoder with the original isolated x86 bitmap uploader.

Linux x86/x86-64 with IA32 execution, GNU as/ld. The pinned executable is
read locally; no original instruction bytes are shipped or committed.
The isolated routine has no external calls or global references.
"""
import argparse
import csv
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np
from bake import decode_bitmap, upload_width
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'research/aoti-offline'))
from extract_rtti import PE, EXPECTED_SHA, census

# Board width=height=32, locked page 0, upload at (4,4). Source rows
# contain distinct patterns; width runs over every unsigned-byte value.
ASM = r'''
.intel_syntax noprefix
.global _start
.section .text
_start:
    mov dword ptr [board+4],1
    mov word ptr [board+8],32
    mov word ptr [board+10],32
    mov dword ptr [board+0x11c],0x10
    mov dword ptr [board+0x128],offset pixels
    mov dword ptr [pattern],0
loop_case:
    mov edi,offset pixels
    mov eax,0x12345678
    mov ecx,1024
    cld
    rep stosd
    mov edi,offset bitmap
    mov eax,[pattern]
    mov ecx,64
fill:
    stosb
    add al,73
    loop fill
    push 16
    push dword ptr [pattern]
    push 4
    push 4
    push offset bitmap
    push offset board
    xor eax,eax
    call uploader
    mov eax,4
    mov ebx,1
    mov ecx,offset pixels
    mov edx,4096
    int 0x80
    cmp eax,4096
    jne failed
    inc dword ptr [pattern]
    cmp dword ptr [pattern],256
    jl loop_case
    xor ebx,ebx
    jmp done
failed:
    mov ebx,1
done:
    mov eax,1
    int 0x80
uploader:
    .incbin "uploader.bin"
.section .bss
.align 4
board: .skip 0x140
pixels: .skip 4096
bitmap: .skip 64
pattern: .skip 4
'''


def verify(exe, execute=False):
    pe = PE(exe)
    if hashlib.sha256(pe.data).hexdigest() != EXPECTED_SHA:
        raise ValueError('wrong reference executable fingerprint')
    # Verify native archive member names via their original pointer table.
    for addr, name in [(0x96AA7C, b'de_font.nbl\0'), (0x9A0994, b'sega.bin\0'),
                       (0x9A0998, b'segafon.bin\0'), (0x9A099C, b'sjis2uni.bin\0')]:
        assert pe.read(pe.u32(addr), len(name)) == name
    code = pe.read(0x4B66B0, 0x4B68A3-0x4B66B0)
    assert code[-3:] == b'\xc2\x18\x00'
    spans = {
        0x4B66BD: '4383fb10578b7c2420895c24307e09bb100000',
        0x4B6717: 'f6871c010000038bd5740a8bc583e0032bd083c204',
        0x4B677C: 'c1f8020fb60c108bc1c1e80683e0036bc0550d00ffff',
        0x4B67AF: '8bc1c1e80483e0036bc055c1ea08',
        0x4B67E5: '8bc1c1e80283e0036bc055c1ea08',
        0x4B6812: '83e1038be86bc955c1e010c1',
        0x4B6864: '83c7044b0f8502ffffff',
        0x4B6882: '8b7424104103f23bcd894c241889742410',
        0x4B8DFA: '8d4c45008a340103c88a51018bca663bd97417',
        0x4B8E1F: 'b8760200008d4c45008a540802',
        0x4B9090: '8b96ec1e000081e203000080c74424141000000079054a83cafc428b0d9013d5007505c1e006eb068d0480c1e00403c18944240c',
        0x4B90E7: '8b4c2414518b4c24100fb6d35255575156e8b3d5ffff',
        0x4B9112: '8898aa010000668988a80100008990ac010000',
        0x4B6612: 'c70600ef8a00e873030000',
        0x4B6637: 'c706ecee8a00c7861c01000010000000c7862001000044000000b9200000006689',
        0x4B6F10: '8b515881fad00700000f8dd3000000',
    }
    for a, h in spans.items():
        expected = bytes.fromhex(h)
        assert pe.read(a, len(expected)) == expected, hex(a)
    print(f'4 original archive name references; {len(spans)} native instruction spans PASS')
    root = Path(__file__).resolve().parents[2] / 'research/aoti-offline'
    with (root/'font-calls.tsv').open(encoding='utf-8', newline='') as f:
        edges = list(csv.DictReader(f, delimiter='\t'))
    for r in edges:
        a, b = int(r['site'], 16), int(r['target'], 16)
        op, rel = pe.unpack('<Bi', a)
        assert op == 0xe8 and a + 5 + rel == b, r
    by_va = {t['vtable']: t for t in census(pe)}
    with (root/'font-slots.tsv').open(encoding='utf-8', newline='') as f:
        slots = list(csv.DictReader(f, delimiter='\t'))
    for r in slots:
        v, off, target = (int(r[k], 16) for k in ('vtable', 'offset', 'target'))
        assert by_va[v]['name'] == '.?AV'+r['class']+'@@', r
        assert pe.u32(v+off) == target, r
    assert by_va[0x8AEFC0]['subobject_offset'] == 0x13c
    print(f'{len(edges)} direct call edges; {len(slots)} RTTI slots PASS')
    if not execute:
        print('Native execution comparison not requested (--execute requires IA32 host).')
        return
    with tempfile.TemporaryDirectory() as tmp:
        p=Path(tmp)
        (p/'uploader.bin').write_bytes(code)
        (p/'test.s').write_text(ASM)
        subprocess.run(['as','--32','test.s','-o','test.o'],cwd=p,check=True)
        subprocess.run(['ld','-m','elf_i386','test.o','-o','test'],cwd=p,check=True)
        raw=subprocess.run([str(p/'test')],cwd=p,check=True,capture_output=True,timeout=10).stdout
    assert len(raw)==256*4096
    images=np.frombuffer(raw,dtype='<u4').reshape(256,32,32)
    for metric in range(256):
        src=bytes((metric+i*73)&255 for i in range(64))
        alpha=decode_bitmap(src).astype(np.uint32)
        w=upload_width(metric)
        expected=np.full((32,32),0x12345678,dtype=np.uint32)
        expected[4:20,4:4+w] = 0xffffff | (alpha[:,:w]<<24)
        assert np.array_equal(images[metric],expected), f'native mismatch width={metric}'
    print('4 original archive name references; 262144 native output/untouched pixel comparisons PASS')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe',type=Path)
    p.add_argument('--execute', action='store_true', help='run original isolated uploader on IA32-capable Linux')
    a=p.parse_args()
    verify(a.exe,a.execute)
