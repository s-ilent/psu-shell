import _repo  # Shared tool import paths
from report_highfps_perf import parse, describe, STAGES


def raw(n):
    return f'0x{n>>32:08X},0x{n&0xffffffff:08X}'


def sample(freq, interval, advances):
    native, replay = interval//3, interval//4
    pace = interval-native-replay
    line = (f'highfps perf rate=120 frequency={freq} intervals=120 ticks={advances} '
            f'elapsed={raw(interval*120)} queries=840,240')
    for k in STAGES:
        value = {'native_work': native, 'replay_policy': replay, 'native_pace': pace}.get(k, replay//5)
        line += f' {k}=120,{raw(value*120)},{raw(value)}'
    return line


for freq in (1000000, 10000000, 0xffffffff):
    for div in (60, 30):
        for advances in (0, 60, 120):
            interval = freq//div
            line = sample(freq, interval, advances)
            r = parse(line)
            assert r[4] == interval*120 and r[3] == advances
            assert f'{advances*freq/(interval*120):.2f} ticks/s' in next(describe(r))
            assert parse('[highfps] '+line)==r
            for damaged in (line.replace('intervals=120', 'intervals=119'),
                            line.replace('queries=840,240', 'queries=-1,240'),
                            line.replace('ticks=', 'oops='),
                            line.replace('elapsed='+raw(interval*120), 'elapsed='+raw(1)),
                            line.replace('native_pace=120', 'native_pace=119')):
                try:
                    parse(damaged)
                except (ValueError, KeyError):
                    pass
                else:
                    raise AssertionError('accepted malformed window')
assert parse('highfps rate=120 good=12') is None
print('18 complete log windows and 90 malformed windows PASS')
