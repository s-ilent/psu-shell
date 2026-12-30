#!/usr/bin/env python3
"""Offline GT7 SDR LUT study; no GPU sampling or runtime performance claim.
Use the current analytic CPU reference and 16-bit encoded RGB entries.
The stress distribution is synthetic, not the distribution of game pixels.
"""
import argparse
from array import array
import json
import math
from test_linear_optics import gt7, srgb


def map_rgb(c):
    return tuple(srgb(x) for x in gt7(c))


def samples(n):
    state = 0x505355

    def rng():
        nonlocal state
        state = (state * 1664525 + 1013904223) & 0xffffffff
        return state / 4294967296

    result = []
    for i in range(n):
        k = i % 5
        c = [rng() for _ in range(3)]
        c = [x if k == 0 else x * 4 if k == 1 else x**4 * 4 if k == 2 else x * .05 if k == 3 else x * 2 for x in c]
        if i % 7 == 0:
            c[i % 3] = 0
        if i % 11 == 0:
            c = [c[0]] * 3
        result.append((c, map_rgb(c)))
    return result


def evaluate(size, shape, cases):
    def decode(t):
        if shape == 'logc':
            q=t*0.7691067976+.092819
            return max(0,(q-.092819)/5.301883 if q<=5.301883*.011361+.092819 else (10**((q-.386036)/.244161)-.047996)/5.555556)
        return 4*t*t if shape == 'sqrt' else math.expm1(t*math.log(65))/16

    def encode(x):
        if shape == 'logc':
            q=5.301883*x+.092819 if x<=.011361 else .244161*math.log10(5.555556*x+.047996)+.386036
            return min(1,max(0,(q-.092819)/0.7691067976))
        return math.sqrt(x/4) if shape == 'sqrt' else math.log1p(x*16)/math.log(65)

    grid = [decode(i/(size-1)) for i in range(size)]
    table = array('H')
    for b in grid:
        for g in grid:
            for r in grid:
                table.extend(int(x*65535+.5) for x in map_rgb((r,g,b)))

    def lookup(c):
        p = [encode(x)*(size-1) for x in c]
        ix = [min(size-2, int(x)) for x in p]
        fr = [x-i for x,i in zip(p,ix)]
        out = [0.,0.,0.]
        for b in range(2):
            for g in range(2):
                for r in range(2):
                    w = (fr[0] if r else 1-fr[0])*(fr[1] if g else 1-fr[1])*(fr[2] if b else 1-fr[2])
                    j = ((ix[2]+b)*size*size+(ix[1]+g)*size+ix[0]+r)*3
                    for k in range(3):
                        out[k] += table[j+k]*w/65535
        return out

    errors = []
    guarded = []
    squared = guarded_squared = 0.
    worst = None
    for c, ref in cases:
        out = lookup(c)
        err = [abs(x-y) for x,y in zip(out,ref)]
        e = max(err)
        ss = sum(x*x for x in err)
        if not errors or e > max_error:
            max_error, worst = e, c
        errors.append(e)
        squared += ss
        if min(c) >= .05 and max(c) <= .8:
            guarded.append(e)
            guarded_squared += ss
    errors.sort()
    return dict(size=size, shaper=shape, samples=len(cases),
                max_error=max_error, p99=errors[int(.99*len(errors))],
                rms=math.sqrt(squared/(3*len(errors))), worst=worst,
                guard='all channels in [0.05,0.8]', guard_samples=len(guarded),
                guard_max=max(guarded, default=0),
                guard_rms=math.sqrt(guarded_squared/(3*len(guarded))) if guarded else None)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--sizes', nargs='+', type=int, default=[33])
    p.add_argument('--shapers', nargs='+', choices=['sqrt','log16','logc'], default=['sqrt'])
    p.add_argument('--samples', type=int, default=10000)
    a = p.parse_args()
    if a.samples < 1 or any(not 2 <= n <= 65 for n in a.sizes):
        p.error('positive sample count and grid size 2..65 required')
    cases = samples(a.samples)
    for size in a.sizes:
        for shape in a.shapers:
            print(json.dumps(evaluate(size,shape,cases)), flush=True)


if __name__ == '__main__':
    main()
