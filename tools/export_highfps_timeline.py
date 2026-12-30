#!/usr/bin/env python3
"""Convert a bounded PSU performance capture to Chrome trace JSON (Tracy/Perfetto)."""
import argparse
import json
import struct
from pathlib import Path

HEADER = struct.Struct('<16I')
ROW = struct.Struct('<8I')
CAP = 4096
STAGES = ('Native work', 'Replay policy', 'Replay setup', 'Draw A',
          'Draw B', 'Reset / post / Present', 'Restore', 'Native pace')


def join(lo, hi):
    return lo | (hi << 32)


def decode(data):
    if len(data) < HEADER.size:
        raise ValueError('truncated header')
    (magic, version, hw, rw, freq, rate, intervals, ticks, count,
     qnative, qreplay, reserved, slo, shi, elo, ehi) = HEADER.unpack_from(data)
    start, end = join(slo, shi), join(elo, ehi)
    if ((magic, version, hw, rw) != (0x54555350, 1, 16, 8) or reserved or
        freq < 240 or rate not in (60, 90, 120, 144, 165, 180, 240) or
        intervals != 120 or ticks > 4*intervals or not 3*intervals <= count <= CAP or
        end <= start or len(data) != HEADER.size + count*ROW.size):
        raise ValueError('invalid header or incomplete capture')
    rows = []
    for stage, frame, tick, slot, a, b, c, d in ROW.iter_unpack(data[HEADER.size:]):
        a, b = join(a, b), join(c, d)
        if stage >= len(STAGES) or not start <= a <= b <= end:
            raise ValueError('invalid stage or timestamp')
        rows.append((stage, frame, tick, slot, a, b))

    # Rows are recorded at completion, so the inclusive replay record comes
    # after its children. Validate the partition and reorder explicitly.
    groups = []
    pos, cursor, previous = 0, start, None
    known_advances = 0
    for _ in range(intervals):
        if pos >= len(rows) or rows[pos][0] != 0:
            raise ValueError('missing native work')
        native = rows[pos]
        _, frame, tick, slot, a, b = native
        if slot or a != cursor:
            raise ValueError('native interval discontinuity')
        if previous is not None:
            advance = (tick-previous[1]) & 0xffffffff
            if (frame-previous[0]) & 0xffffffff != 1 or advance > 4:
                raise ValueError('frame/tick discontinuity')
            known_advances += advance
        previous = (frame, tick)
        pos += 1
        children = []
        while pos < len(rows) and 2 <= rows[pos][0] <= 6:
            children.append(rows[pos]); pos += 1
        if pos+1 >= len(rows):
            raise ValueError('missing replay or pace span')
        replay, pace = rows[pos:pos+2]; pos += 2
        if (replay[:4] != (1, frame, tick, 0) or pace[:4] != (7, frame, tick, 0) or
            replay[4] != b or pace[4] != replay[5]):
            raise ValueError('invalid outer stage partition')
        if len(children) % 5 or len(children) > 15:
            raise ValueError('incomplete replay slot')
        child_end, last_slot = replay[4], 0
        for j in range(0, len(children), 5):
            group = children[j:j+5]
            slot = group[0][3]
            if not last_slot < slot <= 3 or group[0][4] < child_end:
                raise ValueError('overlapping or invalid slot')
            for stage, row in enumerate(group, 2):
                if (row[:4] != (stage, frame, tick, slot) or row[5] > replay[5] or
                    (stage > 2 and row[4] != child_end)):
                    raise ValueError('invalid nested stage sequence')
                child_end = row[5]
            last_slot = slot
        cursor = pace[5]
        groups.append((native, replay, children, pace))
    if pos != len(rows) or cursor != end or not 0 <= ticks-known_advances <= 4:
        raise ValueError('capture total mismatch')

    def us(q):
        # Subtract before conversion, preserving precision for long-running QPC.
        return (q-start)*1_000_000/freq

    events = [{'ph': 'M', 'name': 'thread_name', 'pid': 1, 'tid': 1,
               'args': {'name': 'PSU game thread (recorded)'}}]
    def event(ph, name, q, args=None):
        e = dict(ph=ph, name=name, ts=us(q), pid=1, tid=1)
        if args is not None:
            e['args'] = args
        events.append(e)
    def begin(row):
        stage, frame, tick, slot, a, b = row
        event('B', STAGES[stage], a, dict(frame=frame, tick=tick, slot=slot))
    def finish(row):
        event('E', STAGES[row[0]], row[5])
    def span(row):
        begin(row); finish(row)
    for native, replay, children, pace in groups:
        event('i', 'Native interval frame', native[4])
        span(native)
        begin(replay)
        for row in children:
            span(row)
        finish(replay)
        span(pace)
    event('i', 'Native interval frame', end)
    event('C', 'Capture totals', end, {'Requested Hz': rate,
          'Simulation ticks/s': ticks*freq/(end-start),
          'Native queries/interval': qnative/intervals,
          'Replay queries/interval': qreplay/intervals})
    return {'traceEvents': events, 'displayTimeUnit': 'ms'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    try:
        if args.input.stat().st_size > HEADER.size + CAP*ROW.size:
            raise ValueError('capture exceeds bounded format')
        if args.input.resolve() == args.output.resolve():
            raise ValueError('input and output must differ')
        result = decode(args.input.read_bytes())
        args.output.write_text(json.dumps(result, separators=(',', ':')), encoding='utf-8')
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(f'Wrote {len(result["traceEvents"])} events to {args.output}')


if __name__ == '__main__':
    main()
