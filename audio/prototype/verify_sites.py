"""Read-only exact-span receipts for the nine dormant candidate adapters."""
import hashlib
import struct
import sys
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
SITES = (
    (0x7CF8A1, '5750ff523c', 'edi_eax'),
    (0x7CFD85, '5750ff523c', 'edi_eax'),
    (0x7D018F, '5350ff523c', 'ebx_eax'),
    (0x7D1683, '5052ff573c', 'eax_edx'),
    (0x7D18EB, '508b442464508b442460ff503c', 'eax_stack60'),
    (0x7D3688, '5051ff523c', 'eax_ecx'),
    (0x7D38D7, '5056ff523c', 'eax_esi'),
    (0x7D4E28, '5056ff533c', 'eax_esi'),
    (0x7D5339, '508b44247857ff503c', 'eax_edi'),
)


def verify(archive):
    with ZipFile(archive) as z:
        data = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest() == SHA
    pe = struct.unpack_from('<I', data, 60)[0]
    opt = pe+24
    assert data[pe:pe+4] == b'PE\0\0'
    machine, count = struct.unpack_from('<HH', data, pe+4)
    assert machine == 0x14c and struct.unpack_from('<H',data,opt)[0] == 0x10b
    base = struct.unpack_from('<I',data,opt+28)[0]
    assert base == 0x400000
    size = struct.unpack_from('<H',data,pe+20)[0]
    sections = [struct.unpack_from('<IIII',data,opt+size+40*i+8) for i in range(count)]
    def read(a,n):
        for _,va,rs,raw in sections:
            off=a-base-va
            if 0<=off<=rs-n:
                return data[raw+off:raw+off+n]
        raise AssertionError(hex(a))
    for a,code,name in SITES:
        expected=bytes.fromhex(code)
        assert read(a,len(expected))==expected,hex(a)
        assert len(expected)>=5
        # Demonstrate size-preserving rel32 replacement only, never write the game.
        dummy=0x70000000
        candidate=b'\xe8'+struct.pack('<i',dummy-a-5)+b'\x90'*(len(expected)-5)
        assert len(candidate)==len(expected)
        assert a+5+struct.unpack_from('<i',candidate,1)[0]==dummy
        print(f'{a:08X} {expected.hex()} {name}')
    # Independent speaker-count CALL: cdecl, one DWORD, result consumed in AX.
    assert read(0x774f60,16)==bytes.fromhex('8b4dfc51e8f701000083c404668945f8')
    assert 0x774f69+struct.unpack('<i',read(0x774f65,4))[0]==0x775160
    assert struct.unpack('<7I',read(0x7751c3,28))==(0x77518d,0x775185,0x775195,0x77518d,0x77519d,0x7751a5,0x7751ad)
    # H4: guard the existing timer lock, gate, native refresh dispatches,
    # master caller and teardown; these are evidence, not new patch claims.
    spans = (
        (0x7ce5e0,63,'93f4d9401b08bac9d712f9cb07ec08cf2f4c46f07172533d04761781edb44c02'),
        (0x7cebe7,22,'9cf9e536654511529a48f6cd1c7ce39cae216cc26bcbd7055515893e89ab623f'),
        (0x7cec73,24,'8074eb20406d22a90b929a97d07f6839a4d39145f1562ebdd62832d7d0378df7'),
        (0x7d1fa0,722,'9059d96ab64fc2f40a21ae4539e242ca06dc0a5723eeb29f0fce47852db6d71e'),
        (0x7cf800,307,'d093a8234075a8aad019151efaf6d55aef8c7315c617d52da7892d34de91def7'),
        (0x7d4dc0,113,'f9e2acc874be05b4b29a656effc8bd0d208f206767a27f5c9d6e3fe3c3153512'),
        (0x7d6524,91,'93cfacb9d70d25f1a53e128dd4c90548c60c7a97e5a661ad8e87d5754b6dc52b'),
        (0x7cd880,47,'21d5c6acdc67b1ced42afe4950ae7ae59bf6bf33e3ecf78bd96e9a71e880400a'),
    )
    for a,n,sha in spans:
        assert hashlib.sha256(read(a,n)).hexdigest()==sha,hex(a)
    assert read(0x7ce606,13)==bytes.fromhex('80ba990d0000010f85ea050000')
    assert read(0x7ceb2d,6)==bytes.fromhex('0f84b4000000')
    assert read(0x7cebf6,7)==bytes.fromhex('c680990d000001')
    assert read(0x7cec80,6)==bytes.fromhex('ff15a0318500')
    for a,target in ((0x7cebe9,0x7d57b0),(0x7d653a,0x7d1fa0),
                     (0x7d656f,0x7cf800),(0x7d2198,0x7d4dc0),(0x7cf888,0x7cf480)):
        op,rel=struct.unpack('<Bi',read(a,5))
        assert op==0xe8 and a+5+rel==target,hex(a)
    print(f'{len(SITES)} native output spans, speaker CALL/table, {len(spans)} refresh spans and five call edges PASS; no writes')


if __name__=='__main__':
    verify(sys.argv[1])
