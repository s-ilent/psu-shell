"""Verify the maintainer-supplied OpenAL Soft 1.25.2 Win32 driver for DSOAL.
Static compatibility only: extension queries and playback require Windows.
"""
import hashlib
import json
from pathlib import Path
import sys
from zipfile import ZipFile
from stage_dsoal import exports

ARCHIVE_SHA = '67a0c4b800bd860c93c04f38caf8cbe4875f9c84700ac430efc451f70e265434'
DRIVER_SHA = '606cf8b4c22c7ae00813585279ac045115907bc66d1483eb26355907021ea4b0'
ROOT = 'openal-soft-1.25.2-bin/'
# Source: kcat/dsoal 7ce0fbd4a2f40a8417af0a1e418b44e0c29c7bdf,
# src/dsoal.cpp, load_openal(). Direct-context names are proc-address lookups.
ALC = '''alcCreateContext alcMakeContextCurrent alcProcessContext alcSuspendContext
alcDestroyContext alcGetCurrentContext alcGetContextsDevice alcOpenDevice
alcCloseDevice alcGetError alcIsExtensionPresent alcGetProcAddress alcGetEnumValue
alcGetString alcGetIntegerv alcCaptureOpenDevice alcCaptureCloseDevice
alcCaptureStart alcCaptureStop alcCaptureSamples'''.split()
DIRECT = '''alEnableDirect alDisableDirect alIsEnabledDirect alGetStringDirect
alGetBooleanvDirect alGetIntegervDirect alGetFloatvDirect alGetDoublevDirect
alGetBooleanDirect alGetIntegerDirect alGetFloatDirect alGetDoubleDirect
alGetErrorDirect alIsExtensionPresentDirect alGetProcAddressDirect alGetEnumValueDirect
alListenerfDirect alListener3fDirect alListenerfvDirect alListeneriDirect
alListener3iDirect alListenerivDirect alGetListenerfDirect alGetListener3fDirect
alGetListenerfvDirect alGetListeneriDirect alGetListener3iDirect alGetListenerivDirect
alGenSourcesDirect alDeleteSourcesDirect alIsSourceDirect alSourcefDirect
alSource3fDirect alSourcefvDirect alSourceiDirect alSource3iDirect alSourceivDirect
alGetSourcefDirect alGetSource3fDirect alGetSourcefvDirect alGetSourceiDirect
alGetSource3iDirect alGetSourceivDirect alSourcePlayvDirect alSourceStopvDirect
alSourceRewindvDirect alSourcePausevDirect alSourcePlayDirect alSourceStopDirect
alSourceRewindDirect alSourcePauseDirect alSourceQueueBuffersDirect
alSourceUnqueueBuffersDirect alGenBuffersDirect alDeleteBuffersDirect alIsBufferDirect
alBufferfDirect alBuffer3fDirect alBufferfvDirect alBufferiDirect alBuffer3iDirect
alBufferivDirect alGetBufferfDirect alGetBuffer3fDirect alGetBufferfvDirect
alGetBufferiDirect alGetBuffer3iDirect alGetBufferivDirect alBufferDataDirect
alDopplerFactorDirect alDistanceModelDirect alSpeedOfSoundDirect EAXSetDirect
EAXGetDirect alBufferDataStaticDirect'''.split()


def verify(path):
    raw = Path(path).read_bytes()
    if hashlib.sha256(raw).hexdigest() != ARCHIVE_SHA:
        raise ValueError('OpenAL Soft archive pin mismatch')
    with ZipFile(path) as z:
        driver = z.read(ROOT+'bin/Win32/soft_oal.dll')
        for name in ('COPYING', 'LICENSE-pffft'):
            if not z.read(ROOT+name):
                raise ValueError('missing license: '+name)
    if hashlib.sha256(driver).hexdigest() != DRIVER_SHA:
        raise ValueError('driver pin mismatch')
    named = exports(driver)
    missing = sorted(set(ALC)-named.keys())
    if missing:
        raise ValueError('missing ALC exports: '+', '.join(missing))
    missing = [n for n in DIRECT if n.encode()+b'\0' not in driver]
    if missing:
        raise ValueError('missing direct-context name strings: '+', '.join(missing))
    for name in ('ALC_EXT_direct_context', 'ALC_SOFT_HRTF', 'stereo-encoding', 'stereo-mode', '1.25.2'):
        if name.encode() not in driver:
            raise ValueError('missing expected string: '+name)
    return {'release':'OpenAL Soft 1.25.2','archive_sha256':ARCHIVE_SHA,
            'driver_sha256':DRIVER_SHA,'driver_bytes':len(driver),
            'driver_path':ROOT+'bin/Win32/soft_oal.dll',
            'named_exports':len(named),'required_alc_exports':len(ALC),
            'direct_context_name_strings':len(DIRECT),'runtime_validated':False}


if __name__ == '__main__':
    print(json.dumps(verify(sys.argv[1]),indent=2))
