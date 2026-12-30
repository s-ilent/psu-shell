#!/usr/bin/env python3
"""Decode aggregate highfps perf records from a session psu-fix.log, offline.
Nested replay stages are inclusive in replay_policy, not additive to it.
Entries may carry the shared "[area] " prefix; older unprefixed logs still work.
"""
import argparse
from pathlib import Path

STAGES = ('native_work', 'replay_policy', 'setup', 'draw_a', 'draw_b',
          'present', 'restore', 'native_pace')


def ticks(hi, lo):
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
    prefix = 'highfps perf '
    if not line.startswith(prefix):
        return None
    fields = dict(word.split('=', 1) for word in line[len(prefix):].split())
    rate, freq, intervals, advances = (int(fields[k]) for k in
                                       ('rate', 'frequency', 'intervals', 'ticks'))
    elapsed = ticks(*fields['elapsed'].split(','))
    queries = tuple(map(int, fields['queries'].split(',')))
    spans = {}
    for stage in STAGES:
        count, th, tl, ph, pl = fields[stage].split(',')
        n, total, peak = int(count), ticks(th, tl), ticks(ph, pl)
        if n < 0 or peak > total or (not n and total) or total > peak*n:
            raise ValueError('invalid span: '+stage)
        spans[stage] = (n, total, peak)
    outer = ('native_work', 'replay_policy', 'native_pace')
    if (freq < 240 or intervals != 120 or elapsed <= 0 or
        not 0 <= advances <= 4*intervals or len(queries) != 2 or min(queries) < 0 or
        any(spans[k][0] != intervals for k in outer) or
        sum(spans[k][1] for k in outer) != elapsed):
        raise ValueError('invalid or incomplete measurement window')
    return rate, freq, intervals, advances, elapsed, queries, spans


def describe(record):
    rate, freq, intervals, advances, elapsed, queries, spans = record
    yield (f'target={rate} Hz  simulation={advances*freq/elapsed:.2f} ticks/s  '
           f'interval={1000*elapsed/freq/intervals:.3f} ms  '
           f'queries/interval native={queries[0]/intervals:.1f} replay={queries[1]/intervals:.1f}')
    for k, (n, total, peak) in spans.items():
        if n:
            yield f'  {k:14s} n={n:3d} mean={1000*total/freq/n:8.3f} ms peak={1000*peak/freq:8.3f} ms'


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('log', type=Path)
    args = ap.parse_args()
    valid = 0
    for i, line in enumerate(args.log.read_text(encoding='utf-8', errors='replace').splitlines(), 1):
        try:
            result = parse(line)
            if result is not None:
                valid += 1
                print(f'line {i}:', *describe(result), sep='\n')
        except (ValueError, KeyError) as exc:
            print(f'line {i}: discarded: {exc}')
    if not valid:
        print('No complete highfps performance windows found.')
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
