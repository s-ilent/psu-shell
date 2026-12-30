"""Stage a pinned optional audio dependency for integration; never modify a game directory."""
import argparse
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import struct
import zipfile

RELEASE = 'DSOAL r699-7ce0fbd4 + OpenAL Soft r11190-95095b69'
URL = 'https://github.com/kcat/dsoal/releases/download/latest-master/DSOAL.zip'
SHA256 = 'bd4559f71bdae424512942e638bd93aad5c5bf85feac70dc9b1c975e0ddb6d22'
LIMIT = 64 * 1024 * 1024


def require(ok, message):
    if not ok:
        raise ValueError(message)


def exports(data):
    """Bounded PE32/i386 DLL export parser, with ordinal/function validation."""
    def u16(off): return struct.unpack_from('<H', data, off)[0]
    def u32(off): return struct.unpack_from('<I', data, off)[0]
    require(len(data) >= 64 and data[:2] == b'MZ', 'not a PE file')
    pe = u32(60)
    require(pe <= len(data)-24 and data[pe:pe+4] == b'PE\0\0', 'invalid PE header')
    require(u16(pe+4) == 0x14c and u16(pe+22) & 0x2000, 'not an i386 DLL')
    opt = pe+24
    size = u16(pe+20)
    count = u16(pe+6)
    require(size >= 104 and opt+size+40*count <= len(data) and u16(opt) == 0x10b, 'invalid PE32 optional header')
    require(u32(opt+92) >= 1, 'no export directory')
    er, es = u32(opt+96), u32(opt+100)
    sections = [struct.unpack_from('<IIII', data, opt+size+40*i+8) for i in range(count)]
    def offset(rva, n):
        for _, va, rawsize, raw in sections:
            d = rva-va
            if 0 <= d <= rawsize-n and raw+d+n <= len(data):
                return raw+d
        raise ValueError('unmapped export RVA')
    require(er and es >= 40, 'missing exports')
    e = offset(er, 40)
    base, nf, nn, functions, names, ordinals = struct.unpack_from('<6I', data, e+16)
    require(0 < nf <= 65536 and nn <= nf, 'invalid export counts')
    f, n, o = offset(functions, nf*4), offset(names, nn*4), offset(ordinals, nn*2)
    result = {}
    for i in range(nn):
        start = offset(u32(n+4*i), 1)
        end = data.find(b'\0', start, min(len(data), start+256))
        require(end >= 0, 'unterminated export name')
        index = u16(o+2*i)
        require(index < nf, 'invalid export ordinal')
        target = u32(f+4*index)
        require(target and not er <= target < er+es, 'missing or forwarded export')
        offset(target, 1)
        name = data[start:end].decode('ascii')
        require(name not in result, 'duplicate export')
        result[name] = base+index
    return result


def members(z):
    files = {}
    total = 0
    for info in z.infolist():
        if info.is_dir(): continue
        p = PurePosixPath(info.filename)
        require(not p.is_absolute() and '..' not in p.parts and '\\' not in info.filename, 'unsafe archive path')
        key = str(p).lower()
        require(key not in files, 'duplicate archive path')
        total += info.file_size
        require(total <= LIMIT, 'oversized archive')
        files[key] = info
    return files


def inspect_archive(raw, mode, expected=SHA256):
    require(hashlib.sha256(raw).hexdigest() == expected, 'archive hash mismatch; rolling tag may have changed')
    with zipfile.ZipFile(io.BytesIO(raw)) as outer:
        outer_files = members(outer)
        nested = [i for k,i in outer_files.items() if k.endswith('.zip')]
        require(len(nested) == 1, 'expected one nested release ZIP')
        with zipfile.ZipFile(io.BytesIO(outer.read(nested[0]))) as z:
            files = members(z)
            prefix = ('dsoal+hrtf' if mode == 'headphones' else 'dsoal') + '/'
            # CI packaging names are fixed; accept an enclosing directory only
            # by matching a unique Win32 pair, not by selecting arbitrary DLLs.
            candidates = [k[:-len('dsound.dll')] for k in files if k.endswith(prefix+'win32/dsound.dll')]
            require(len(candidates) == 1, 'missing/ambiguous Win32 backend')
            root = candidates[0]
            payload = {}
            for name in ('dsound.dll', 'dsoal-aldrv.dll', 'alsoft.ini'):
                require(root+name in files, 'missing '+name)
                payload[name] = z.read(files[root+name])
            ds = exports(payload['dsound.dll'])
            require(ds.get('DirectSoundCreate8') == 11, 'DirectSoundCreate8 ordinal mismatch')
            require('DirectSoundCreate' in ds, 'missing online DirectSoundCreate named export')
            al = exports(payload['dsoal-aldrv.dll'])
            require({'alGetString','alcOpenDevice','alcGetProcAddress'} <= al.keys(), 'missing OpenAL exports')
            docs = root[:-len('win32/')]+'documentation/'
            for key,info in files.items():
                if key.startswith(docs):
                    name=PurePosixPath(info.filename).name
                    require('Documentation/'+name not in payload, 'duplicate documentation basename')
                    payload['Documentation/'+name] = z.read(info)
            require('Documentation/DSOAL-License.txt' in payload and 'Documentation/OpenALSoft-License.txt' in payload, 'missing upstream licenses')
            return payload


def stage(archive, out, mode):
    raw = Path(archive).read_bytes()
    payload = inspect_archive(raw, mode)
    require(not out.exists(), 'destination already exists; refusing overwrite')
    out.mkdir(parents=True, exist_ok=False)
    for name, data in payload.items():
        p = out/name
        p.parent.mkdir(parents=True, exist_ok=True)
        with p.open('xb') as f: f.write(data)
    manifest = {'release': RELEASE, 'archive_sha256': SHA256, 'source_url': URL,
                'mode': mode, 'runtime_validated': False,
                'files': {name: hashlib.sha256(data).hexdigest() for name,data in sorted(payload.items())}}
    (out/'manifest.json').write_text(json.dumps(manifest, indent=2)+'\n', encoding='utf-8')
    return manifest


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive', type=Path)
    p.add_argument('output', type=Path, help='new staging directory, not the game installation')
    p.add_argument('--mode', choices=('speakers','headphones'), required=True)
    a = p.parse_args()
    try:
        print(json.dumps(stage(a.archive, a.output, a.mode), indent=2))
    except (ValueError, OSError, struct.error, zipfile.BadZipFile) as e:
        p.exit(1, str(e)+'\n')
