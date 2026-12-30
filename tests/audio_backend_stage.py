"""Synthetic PE/export and archive checks. No downloaded binaries or execution."""
import hashlib
import io
from pathlib import Path
import struct
import sys
import zipfile
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools/audio'))
from stage_dsoal import exports, inspect_archive


def dll(names, base=11, machine=0x14c):
    b = bytearray(2048)
    b[:2]=b'MZ';struct.pack_into('<I',b,60,128)
    b[128:132]=b'PE\0\0';struct.pack_into('<HH',b,132,machine,1)
    struct.pack_into('<HH',b,148,224,0x2000)
    opt=152;struct.pack_into('<H',b,opt,0x10b)
    struct.pack_into('<III',b,opt+92,16,0x1000,0x180)
    sec=opt+224;struct.pack_into('<IIII',b,sec+8,0x600,0x1000,0x600,0x200)
    n=len(names);struct.pack_into('<6I',b,0x210,base,n,n,0x1040,0x1080,0x10c0)
    s=0x300
    for i,name in enumerate(names):
        struct.pack_into('<I',b,0x240+i*4,0x1200+i)
        struct.pack_into('<I',b,0x280+i*4,0x1000+s-0x200)
        struct.pack_into('<H',b,0x2c0+i*2,i)
        b[s:s+len(name)+1]=name.encode()+b'\0';s+=len(name)+1
        b[0x400+i]=0xc3
    return bytes(b)


def package(ds, al, omit='', extra=None):
    inner=io.BytesIO()
    with zipfile.ZipFile(inner,'w') as z:
        for folder in ('DSOAL','DSOAL+HRTF'):
            for name,data in [('Win32/dsound.dll',ds),('Win32/dsoal-aldrv.dll',al),('Win32/alsoft.ini',b'[general]\n'),('Documentation/DSOAL-License.txt',b'license'),('Documentation/OpenALSoft-License.txt',b'license')]:
                if name!=omit:z.writestr(folder+'/'+name,data)
        if extra:z.writestr(extra,b'bad')
    out=io.BytesIO()
    with zipfile.ZipFile(out,'w') as z:z.writestr('DSOAL_r699.zip',inner.getvalue())
    return out.getvalue()


def inspect(raw, mode='headphones'):
    return inspect_archive(raw,mode,hashlib.sha256(raw).hexdigest())


def reject(fn):
    try:fn()
    except (ValueError,struct.error):return
    raise AssertionError('expected failure')


if __name__=='__main__':
    ds=dll(['DirectSoundCreate8','DirectSoundCreate']);al=dll(['alGetString','alcOpenDevice','alcGetProcAddress'],1)
    raw=package(ds,al)
    assert exports(ds)=={'DirectSoundCreate8':11,'DirectSoundCreate':12}
    assert inspect(raw)['dsound.dll']==ds and inspect(raw,'speakers')['dsoal-aldrv.dll']==al
    reject(lambda:inspect_archive(raw,'headphones','0'*64))
    reject(lambda:inspect(package(dll(['DirectSoundCreate8','DirectSoundCreate'],10),al)))
    reject(lambda:inspect(package(dll(['DirectSoundCreate8','DirectSoundCreate'],machine=0x8664),al)))
    reject(lambda:inspect(package(dll(['DirectSoundCreate8']),al)))
    reject(lambda:inspect(package(dll(['DirectSoundCreate']),al)))
    reject(lambda:inspect(package(ds,dll(['alGetString'],1))))
    reject(lambda:inspect(package(ds,al,'Win32/dsoal-aldrv.dll')))
    reject(lambda:inspect(package(ds,al,'Documentation/DSOAL-License.txt')))
    reject(lambda:inspect(package(ds,al,extra='../escape')))
    reject(lambda:inspect(package(ds,al,extra='DSOAL/WIN32/DSOUND.DLL')))
    reject(lambda:exports(ds[:250]))
    print('2 backend variants, 11 malformed/pin/architecture/export/package rejection cases PASS')
