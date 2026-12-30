"""Pinned AOTI offline audio queue, stream identity and PCM mixer receipts."""
import hashlib
import struct
import sys
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
SPANS = '''queue_in 007cd960 287 5efa756a482274e593dc10828f21a3f8515a71a2dbe9814e21f771ad886bdf21
queue_stage 007ce510 205 029e8861b625ec8b4fb16ad96f333b1e8d7c80786b6463759504fd1abd2d7831
timer_transfer 007ce810 190 93a7d3ff4db9586feab6a6407f638acd7ac322879b963e75c75ad7cdacf9e0c2
timer_in_pop 007ceadd 64 545a9ce8f773b0918f603ac8f57b2fe2755f98c3c045eb55f0cad458e9e0d7ae
timer_stage_pop 007ceb33 180 b9e426ed05360e348d29f23c28320ecea7c763418bedaa1b8304ee051b4d0137
timer_lock 007ce5e0 51 0cb2ece6113988799893e4662d21c3c900362ef279a455419271236fa7842bea
timer_unlock 007cec73 24 8074eb20406d22a90b929a97d07f6839a4d39145f1562ebdd62832d7d0378df7
command_decode 007d6280 110 514a1c4662b3c8dfdce429258d717b9eb5c69a2801a52f9fd0f8c3892ba4adfd
command_secondary 007d6354 56 0e2a2323c1d7dd41dd291a4f5a3d602f6e342a38875ed6149a7a2b39ff02e512
master_gain 007d6524 91 93cfacb9d70d25f1a53e128dd4c90548c60c7a97e5a661ad8e87d5754b6dc52b
group_A 007d1b90 53 d860fc8cf120e94166f181c633eb67393fa35a9a02a3afd73a25154285ebdb40
group_B 007d3b10 56 52ee769366d9f037d91f4644d5e87c4efb214dd1909dabe934689ec07313d426
control_api 007cdef0 64 da3df8bfde860320ca02d20b747af0a3f33f0ae5d9b3dca27c16e64525d113d8
stop_voice 007d4736 31 87dd8d9e890162cbdf147f8b29a3c3547771e7d177564b901118875c453b3a73
shutdown 007cd880 47 21d5c6acdc67b1ced42afe4950ae7ae59bf6bf33e3ecf78bd96e9a71e880400a
owner_ctor 0076de40 754 60e25b84ef569041f249c669ec39b46d04b70424fb6d74188aa7e0f2ebd4066f
owner_dtor 0076e170 178 1e51d4eace0afdcc96869e9d2d0413a27ecc9931e0a80cb8bd6828004e0439cc
stream_class_select 00801620 50 f53e1ddcae89a94fd0b0aefe8fea908dbecaeb8d891c7dda8c2c5abcdcc99d0f
stream_class_ordinary 00801744 35 9909e27da4c8b52f55447aa78fe18fd6beae1763829771b7f8b54946dea2515f
stream_init 00801560 192 fc6c46dfe2fd7c73155c85160a77918f80cd3364e416c62cf4ed3bfe2c48fad1
stream_subrecords 0080184c 78 7630d8b5b8c9815cf5eab47103a6952b27404a14df3047ee1e012e6305a5abf0
stream_lookup 008010f0 64 4e8097974a4cb2038a178397068d5a5f156a625ccd09a0b5278eb748db1f5bb9
stream_refresh 00801d30 119 3003ebef0bc4aa9adba6bfc8fb9835db5e1544ba334580508252e6a49c419405
stream_dispatch 00801420 114 d4068a059c894a395a0b5729a0bfce8458fd033534e57312ea5c5dd704cfe03e
ordinary_vtable 00803d10 62 01bb7ee20525541d6547125e2ee91b132c40d456847af8e8013ac59aabb639e2
selector0_enable 0076e980 62 48b57a5b7493aed1af3a67ad8db20987d5bc435cb6a12d26e890b0c263746085
selector0_stop 0076e2e0 74 a420d1b10752535d984b25e5665e32acce859351a7d459fda353e2001989f28e
selector1_start 0076ea90 112 11216bb90247fac42bcb79569747a8a1e5d7e9caed2c38af8c0aa61eb1f4033e
selector1_segment 0076eb00 117 07626df79ddf551cf3a3b7fe3158b522f7437a43b44531aa6feed7b973ba964b
mix_coeff_A 0074b6cb 52 06db4ff34303339994140da8d0a56723a51f6a31ff949006bff9942936a44d4b
mix_coeff_B 0074b96c 55 c0b982223f53190d7d183a9698de549104e5a9548d17772e6bfad5dd1a603511
mix_coeff_C 0074bbcf 43 d9fdbf4ed19ccadcb64e15ad84932da0a1c70f6dfdfbd2b40ecb094b8238d75b
pcm_mix_A 0074b770 98 0828572e00afc682bac2c1e67cf4670959d54c1f043e75cd08e3bc7c4e46d707
mix_dispatch 0074d604 35 6ed7df5c3415d604da32c866c97d652f66b1967395c1559566dc7a6afa4fbca7'''
CALLS = '''7ce87b 7ce510
7ce8c1 7d5c90
7ceb86 7d6280
7d653a 7d1fa0
7d6556 7d1b90
7d655c 7d3b10
7d656f 7cf800
7cdf27 7cd960
7d63b6 7d4700
7cd892 7cf0e0
76df5c 7fffe0
76e069 7fffe0
800d1e 801560
801635 803f30
80174e 803d10
801d58 801390
801d84 801420
76e9b0 76e2e0
76eae6 800060
76eb5b 800080
76e1a1 800010
76e1e5 800010
76e219 7fffd0
800dd2 801d30
753f08 76e390
754168 76e390
74d612 74b5e0
74d619 74b8a0
74d622 74bb20'''


def verify(archive):
    with ZipFile(archive) as z:
        b = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(b).hexdigest() == SHA
    pe = struct.unpack_from('<I', b, 60)[0]
    opt = pe + 24
    assert b[pe:pe+4] == b'PE\0\0'
    machine, count = struct.unpack_from('<HH', b, pe+4)
    assert machine == 0x14c
    size = struct.unpack_from('<H', b, pe+20)[0]
    assert struct.unpack_from('<I', b, opt+28)[0] == 0x400000
    sections = [struct.unpack_from('<IIII', b, opt+size+40*i+8) for i in range(count)]

    def read(a, n):
        for _, va, rs, raw in sections:
            off = a-0x400000-va
            if 0 <= off <= rs-n:
                assert raw+off+n <= len(b)
                return b[raw+off:raw+off+n]
        raise AssertionError(hex(a))

    for line in SPANS.splitlines():
        name, a, n, sha = line.split()
        assert hashlib.sha256(read(int(a,16), int(n))).hexdigest() == sha, name
    for line in CALLS.splitlines():
        a, target = (int(x,16) for x in line.split())
        op, rel = struct.unpack('<Bi', read(a,5))
        assert op == 0xe8 and a+5+rel == target, line
    def dispatch(byte_table, address_table, index):
        return struct.unpack('<I', read(address_table+4*read(byte_table+index,1)[0],4))[0]
    assert dispatch(0x7d6ec4, 0x7d6ea8, 0x20) == 0x7d6354
    assert dispatch(0x7d6f3c, 0x7d6f28, 0) == 0x7d6370
    assert dispatch(0x7d6f88, 0x7d6f4c, 1) == 0x7d6524
    assert dispatch(0x7d6f88, 0x7d6f4c, 0) == 0x7d638c
    assert dispatch(0x7d6ff8, 0x7d6fcc, 0) == 0x7d63a7
    assert struct.unpack('<f', read(0x909e30,4))[0] == 1024.0
    print(f'{len(SPANS.splitlines())} spans, {len(CALLS.splitlines())} calls, 5 command dispatches and PCM constant PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
