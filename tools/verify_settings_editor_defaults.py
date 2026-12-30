"""Read-only verification of editor metadata against original missing-key defaults."""
import csv
import hashlib
from pathlib import Path
import re
import struct
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
from verify_settings_native import mapped, OFF_SHA


def verify(archive, header, schema):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    rows = re.findall(r'\{"([a-z0-9_]+)","([A-Z0-9_]+)","([A-Z0-9_]+)",(0x[0-9A-F]+)\}', header)
    assert len(rows) == len({(s,k) for s,k,_,_ in rows}) == 28
    fields = {(r[1],r[2]):r for r in csv.reader(schema.splitlines(),delimiter='\t') if r}
    def text(va):
        return read(va,64).split(b'\0')[0].decode('ascii')
    def ptr(b):
        return struct.unpack('<I',b)[0]
    for section,key,value,va in rows:
        va=int(va,16)
        if key=='BUFFER_TYPE':
            code=read(va-15,21)
            assert code[0]==code[5]==code[10]==0x68 and code[15:]==bytes.fromhex('ff15e0308500')
            assert text(ptr(code[1:5]))==value
            key_va,section_va=ptr(code[6:10]),ptr(code[11:15])
        else:
            code=read(va-12,18)
            assert code[0]==0x6a and code[2]==code[7]==0x68 and code[12:]==bytes.fromhex('ff15dc318500')
            assert code[1]==int(value)
            key_va,section_va=ptr(code[3:7]),ptr(code[8:12])
        assert text(key_va)==key and text(section_va)==section
        assert value in {c.split('=',1)[0] for c in fields[section,key][4].split(';')}
    pad = [r for r in rows if r[0]=='gamepad1']
    assert len(pad)==17 and {r[1] for r in pad}=={k for s,k in fields if s=='gamepad1'}
    differing = [k for s,k,v,_ in pad if v!=fields[s,k][5].split(',')[0]]
    print('Missing native defaults: 28 API/key/section/value receipts; 17 controller defaults;',len(differing),'differ from preset A:',', '.join(differing))


if __name__ == '__main__':
    verify(sys.argv[1],(ROOT/'settings/native_defaults.h').read_text(),(ROOT/'settings/settings.tsv').read_text(encoding='utf-8'))
