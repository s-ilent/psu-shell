"""Verify both actual pinned Win32 DSOAL variants, including driver requirements.
No loading or playback; no files are installed in a game directory.
"""
import hashlib
import json
from pathlib import Path
import struct
import sys
from stage_dsoal import inspect_archive, exports, require, SHA256, RELEASE
from verify_openal_soft import ALC, DIRECT

PAIR = {
    'dsound.dll': '9efc210663f22a09a9733f86df53d0dd76950a12de7524848197c2c5682db317',
    'dsoal-aldrv.dll': 'cf927dc19029c10edba3e30dcb9bcc4c8d4d7bdeb5e520f4771fc95185813dbc',
}
CONFIG = {
    'speakers': '8178efe3b359325a9230496982e64c4add84a8579a0b1b7b2ef989d944db29ae',
    'headphones': '7e1769e20c5b2a50e7ec98bfdb7640b29327c1c6114e77153354060790749e1b',
}


def imports(data):
    """Direct import names only; not a dynamic-loader/dependency resolution test."""
    exports(data)  # validate PE32/i386 DLL layout first
    pe = struct.unpack_from('<I', data, 60)[0]
    opt = pe+24
    count = struct.unpack_from('<H', data, pe+6)[0]
    size = struct.unpack_from('<H', data, pe+20)[0]
    require(size >= 112, 'missing import directory slot')
    rva, length = struct.unpack_from('<II', data, opt+104)
    sections = [struct.unpack_from('<IIII', data, opt+size+40*i+8) for i in range(count)]
    def offset(address, n):
        for _, va, rs, raw in sections:
            d = address-va
            if 0 <= d <= rs-n and raw+d+n <= len(data):
                return raw+d
        raise ValueError('unmapped import RVA')
    require(rva and 20 <= length <= 65536, 'missing or invalid imports')
    names = []
    for i in range(length//20):
        entry = struct.unpack_from('<5I', data, offset(rva+20*i,20))
        if not any(entry): return sorted(names, key=str.lower)
        start = offset(entry[3],1)
        end = data.find(b'\0',start,min(start+256,len(data)))
        require(end > start, 'invalid import name')
        names.append(data[start:end].decode('ascii'))
    raise ValueError('unterminated import table')


def verify(path):
    raw = Path(path).read_bytes()
    variants = {m: inspect_archive(raw,m) for m in CONFIG}
    for mode,payload in variants.items():
        for name,sha in {**PAIR,'alsoft.ini':CONFIG[mode]}.items():
            require(hashlib.sha256(payload[name]).hexdigest()==sha, 'unexpected '+mode+'/'+name)
        for name,commit in [('DSOAL-Version.txt','7ce0fbd4a2f40a8417af0a1e418b44e0c29c7bdf'),('OpenALSoft-Version.txt','95095b698085511701c9d77b0f2f4df49b2597a8')]:
            require(commit.encode() in payload['Documentation/'+name], 'version mismatch: '+name)
    h = variants['headphones']
    require(h['alsoft.ini'].decode('ascii').splitlines()==['[general]','channels=stereo','stereo-mode=headphones','stereo-encoding=hrtf'], 'unexpected HRTF config')
    d = h['dsoal-aldrv.dll']
    names = exports(d)
    require(set(ALC)<=names.keys(), 'missing required ALC exports')
    require(all(n.encode()+b'\0' in d for n in DIRECT), 'missing direct-context name strings')
    require(all(n in d for n in (b'ALC_EXT_direct_context',b'ALC_SOFT_HRTF')), 'missing extension strings')
    return {'release':RELEASE,'archive_sha256':SHA256,'pair_sha256':PAIR,'config_sha256':CONFIG,
            'pair_bytes':{n:len(h[n]) for n in PAIR},'direct_imports':{n:imports(h[n]) for n in PAIR},
            'dsound_named_exports':len(exports(h['dsound.dll'])),'direct_sound_create8_ordinal':11,
            'direct_sound_create_named_export':True,
            'openal_named_exports':len(names),'required_alc_exports':len(ALC),
            'direct_context_name_strings':len(DIRECT),'variants_verified':list(variants),
            'runtime_validated':False}


if __name__=='__main__':
    print(json.dumps(verify(sys.argv[1]),indent=2))
