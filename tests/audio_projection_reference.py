"""Compare continuous listener projection with a model of the pinned PE's polar math.
No game execution: extract the original constants and quarter-wave lookup table.
"""
import ctypes as C
import hashlib
import math
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]


def f32(v):
    return C.c_float(v).value


class Vec(C.Structure):
    _fields_ = [(axis, C.c_float) for axis in 'xyz']


def image(path):
    with ZipFile(path) as archive:
        data = archive.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest() == '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
    pe = struct.unpack_from('<I', data, 60)[0]
    opt = pe + 24
    assert struct.unpack_from('<I', data, opt+28)[0] == 0x400000
    start = opt + struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<8s4I', data, start+i*40)
                for i in range(struct.unpack_from('<H', data, pe+6)[0])]

    def read(va, size):
        rva = va - 0x400000
        for _, _, v, raw_size, raw in sections:
            if v <= rva and rva+size <= v+raw_size:
                return data[raw+rva-v:raw+rva-v+size]
        raise AssertionError(hex(va))
    return read


def compare(project, read):
    def value(va):
        return struct.unpack('<f', read(va, 4))[0]
    denominator, numerator, unit, pi, turn, fixed = map(value, (
        0x909e84, 0x90999c, 0x85a398, 0x85a538, 0x909ad4, 0x909a04))
    assert (denominator, numerator, turn) == (400, 255, 360)
    assert value(0x9099a4) == 2
    table = struct.unpack('<1025f', read(0x8535d0, 4100))
    interp = struct.unpack('<16f', read(0x92f2a0, 64))

    def native(source, origin, look, factor):
        x, y, z = (f32(a-b) for a, b in zip((source.x, source.y, source.z), (origin.x, origin.y, origin.z)))
        lx, lz = f32(look.x-origin.x), f32(look.z-origin.z)
        a, b = f32(math.atan2(lz, lx)), f32(math.atan2(z, x))
        raw = math.trunc((a-b+pi)/(2*pi)*turn)
        angle = int(math.fmod(720-(raw & 0xffff), 360)) & 0xffff
        key = math.trunc((angle or 360)*fixed)
        i, q, frac = (key >> 4) & 1023, (key >> 14) & 3, interp[key & 15]
        sn = table[i] + (table[i+1]-table[i])*frac
        cs = table[1024-i] + (table[1023-i]-table[1024-i])*frac
        sn, cs = ((sn, cs), (cs, -sn), (-sn, -cs), (-cs, sn))[q]
        radius = math.trunc(math.sqrt(f32((x*x+y*y+z*z)*factor))*numerator/denominator)*unit
        length = math.sqrt(x*x+y*y+z*z)
        h = math.hypot(x, z)/length if length else 0
        return (sn*radius*h, radius*y/length if length else 0, cs*radius*h), radius, angle, raw

    def projection(source, origin, look, factor, expected=True):
        out = Vec(19, 20, 21)
        ok = project(C.byref(out), C.byref(source), C.byref(origin), C.byref(look), factor)
        assert bool(ok) == expected
        if not ok:
            assert (out.x, out.y, out.z) == (19, 20, 21)
        return out.x, out.y, out.z

    rng = random.Random(1414)
    max_radius, max_angle, wrapped, seam = 0., 0., 0, 0
    for i in range(150000):
        origin = Vec(*(rng.uniform(-1000, 1000) for _ in range(3)))
        source = Vec(*(rng.uniform(-1000, 1000) for _ in range(3)))
        look = Vec(*(rng.uniform(-1000, 1000) for _ in range(3)))
        factor = f32(rng.uniform(.01, 4))
        out = projection(source, origin, look, factor)
        old, radius, angle, raw = native(source, origin, look, factor)
        radial = abs(math.hypot(*out)-radius)
        max_radius = max(max_radius, radial)
        assert radial < .0501, (i, radial)
        oh, nh = math.hypot(old[0], old[2]), math.hypot(out[0], out[2])
        if oh and nh:
            err = abs(math.degrees(math.atan2(old[0]*out[2]-old[2]*out[0], old[0]*out[0]+old[2]*out[2])))
            if angle > 360:
                wrapped += 1
            if raw == -16 and angle == 0:
                seam += 1
                assert 15 <= err <= 17, err  # native zero-remainder anomaly
            else:
                max_angle = max(max_angle, err)
                assert err <= 1.02, (i, raw, angle, err)
    # Cardinal signs, vertical sources, zero distance and invalid inputs.
    o, l = Vec(0, 0, 0), Vec(0, 0, -1)
    assert projection(Vec(10, 0, 0), o, l, 1)[0] < 0
    assert projection(Vec(0, 0, -10), o, l, 1)[2] < 0
    assert projection(Vec(0, 0, 10), o, l, 1)[2] > 0
    assert projection(Vec(0, 10, 0), o, l, 1)[1] > 0
    assert projection(o, o, l, 1) == (0, 0, 0)
    assert projection(Vec(1, 2, 3), o, l, 0) == (0, 0, 0)
    projection(Vec(1, 2, 3), o, Vec(0, 1, 0), 1, False)
    projection(Vec(float('nan'), 0, 0), o, l, 1, False)
    projection(Vec(1, 2, 3), o, l, -1, False)
    projection(Vec(1, 2, 3), o, l, float('inf'), False)
    projection(Vec(1e6, 0, 0), o, l, 1, False)
    # Sub-degree and sub-distance-word movement is continuous.
    assert projection(Vec(100, 0, .01), o, l, 1) != projection(Vec(100, 0, .02), o, l, 1)
    assert projection(Vec(.01, 0, 0), o, l, 1) != projection(Vec(.02, 0, 0), o, l, 1)
    assert wrapped and seam
    print(f'150000 modeled native comparisons: max radius delta {max_radius:.6f}, max ordinary yaw delta {max_angle:.6f} deg; {wrapped} wrapped angles and {seam} zero-remainder anomalies corrected')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp)/'projection.c'
        lib = Path(tmp)/'projection.so'
        src.write_text('#include "audio/spatial/projection.h"\nint project(psu_spatial_vec *p,const psu_spatial_vec *s,const psu_spatial_vec *o,const psu_spatial_vec *l,float f){return psu_spatial_project(p,s,o,l,f);}\n')
        subprocess.run(['cc', '-O2', '-shared', '-fPIC', '-I', str(ROOT), str(src), '-lm', '-o', str(lib)], check=True)
        project = C.CDLL(str(lib)).project
        project.argtypes = [C.POINTER(Vec)]*4+[C.c_float]
        project.restype = C.c_int
        compare(project, image(sys.argv[1]))
