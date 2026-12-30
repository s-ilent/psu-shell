import _repo  # Shared tool import paths
from report_highfps_hooks import parse, describe, FAMILIES


def row(c, nested, q, n, missed, total, peak):
    return (f'{c},{nested},{q},{n},{missed},0x{total>>32:X},0x{total&0xffffffff:X},'
            f'0x{peak>>32:X},0x{peak&0xffffffff:X}')


valid = bad = 0
for phase in ('native', 'replay'):
    for freq in (1000000, 10000000, 0xffffffff):
        value = row(4096, 128, 256, 64, 0, 64*freq, freq)
        line = f'highfps hooks rate=240 frequency={freq} end=0x1,0x2 phase={phase}'
        for family in FAMILIES:
            line += ' '+family+'='+value
        r = parse(line)
        assert r[2] == 0x100000002 and r[3] == phase and len(r[4]) == 10
        assert 'sampled_mean=1000000.000 us' in list(describe(r))[1]
        assert parse('[highfps] '+line)==r
        valid += 1
        for damaged in (line.replace('phase='+phase, 'phase=other'),
                        line.replace('frequency='+str(freq), 'frequency=0'),
                        line.replace('font='+value, 'font='+row(1,0,0,2,0,2,1)),
                        line.replace('font='+value, 'font='+row(1,0,0,1,0,0,1)),
                        line.replace('font='+value, 'font='+row(1,0,0,0,0,1,1)),
                        line.replace('font='+value, 'bad='+value)):
            try:
                parse(damaged)
            except (ValueError, KeyError):
                bad += 1
            else:
                raise AssertionError('accepted malformed record')
assert parse('highfps perf rate=120') is None
print(f'{valid} hook records and {bad} malformed records PASS')
