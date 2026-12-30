#!/usr/bin/env python3
"""Decode sampled callback costs from a developer timeline session log.
The sampled mean is not an exact inclusive frame cost; nested callbacks are
charged to the outer callback and adapter context-save cost is not measured.
Entries may carry the shared "[area] " prefix; older unprefixed logs still work.
"""
import argparse
from pathlib import Path

FAMILIES = ('camera', 'group', 'font', 'lod', 'model', 'motion',
            'material', 'particle', 'csd', 'lock')


def qpc(hi, lo):
    h, l = int(hi, 16), int(lo, 16)
    if not (0 <= h <= 0xffffffff and 0 <= l <= 0xffffffff):
        raise ValueError('invalid QPC word')
    return (h << 32) | l


def strip_area(line):
    if line.startswith('['):
        end = line.find('] ')
        if end > 1:
            return line[end + 2:]
    return line


def parse(line):
    line = strip_area(line)
    if not line.startswith('highfps hooks '):
        return None
    fields = dict(w.split('=', 1) for w in line.split()[2:])
    rate, freq = int(fields['rate']), int(fields['frequency'])
    end = qpc(*fields['end'].split(','))
    phase = fields['phase']
    if freq < 240 or rate not in (60, 90, 120, 144, 165, 180, 240) or phase not in ('native', 'replay'):
        raise ValueError('invalid hook capture header')
    rows = {}
    for family in FAMILIES:
        c, nested, queries, n, missed, th, tl, ph, pl = fields[family].split(',')
        c, nested, queries, n, missed = map(int, (c, nested, queries, n, missed))
        total, peak = qpc(th, tl), qpc(ph, pl)
        if (min(c, nested, queries, n, missed) < 0 or n+missed > c or
            peak > total or total > n*peak or (not n and total)):
            raise ValueError('invalid hook counters: '+family)
        rows[family] = c, nested, queries, n, missed, total, peak
    return rate, freq, end, phase, rows


def describe(record):
    rate, freq, end, phase, rows = record
    yield f'target={rate} Hz phase={phase} capture_end={end}'
    for family, (calls, nested, queries, n, missed, total, peak) in rows.items():
        if not (calls or nested):
            continue
        sample = f'sampled_mean={total*1e6/freq/n:.3f} us sampled_max={peak*1e6/freq:.3f} us' if n else 'no timing samples'
        yield (f'  {family:9s} calls={calls:7d} nested={nested:7d} queries={queries:7d} '
               f'samples={n:5d} missed={missed:4d} {sample}')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('log', type=Path)
    args = ap.parse_args()
    valid = 0
    for i, line in enumerate(args.log.read_text(encoding='utf-8', errors='replace').splitlines(), 1):
        try:
            record = parse(line)
            if record is not None:
                valid += 1
                print(f'line {i}:', *describe(record), sep='\n')
        except (ValueError, KeyError) as exc:
            print(f'line {i}: discarded: {exc}')
    if not valid:
        print('No hook capture records found.')
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
