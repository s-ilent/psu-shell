"""Read-only native path and legacy system-setting receipts."""
import hashlib
import struct
import sys
from zipfile import ZipFile
from verify_settings_language_assets import mapping, OFF_SHA

SPANS = '''ini_start 00758540 307 a50adfec32ea5487584ddcf3e05a9d11c0f10b7f23c0e9cbda1baf5d0edacabb
mkdir 00758680 262 2d32e0d7e24dfd16a54407fd87f724a1c4c63579694d2473a517871aa6f017e0
shell_folder 00758790 80 c8a5c626449366c35b520d4155b8b1b46e4ebf07c5dcce171813b70b192165ad
path_defaults 00758899 440 8c857e8027d8be0f37dfca243924c80d59c543ac50d8916c9d8381a20d280a20
server_defaults 00759014 130 5dbaf44b7018cb694d2a7b68fc9d7945b03cd71bd8fb8d1132fe6cf0d3124005
path_copy 0075e5f0 148 b207130757c008df9af2dc457f922be194b0a263a15cd94b4aeb41272867d2ad
media_get 0075fe50 42 3d7fc392d7075123b56ce8a969f56b8c1c375b14f6d1eace0e5b5c3f0de9e425
media_open 006ca271 175 79d7baead1873a641f98dd6e5e89ddacefef79858253039b25f4d46886e8b7ac
movie_init 00774c20 175 9ef44f9c3e105cf9868281a00caf87dd3a580bd9bbc8da0d56dc2cb459a250ae
backup_path 006c9a80 270 220030e0853653bba30f7c5b1a28723dc5d8e781e7b71b17ce014227fe291175
backup_start 006c9b90 251 5daf21eb88c8aec990af351072d169ad7356dcc37a07a38e750e4ef5fdb80092
screenshot_name 00550a40 129 e115971a82ab4ce303c95b4f48f93464758e412e37ddfa783d11067d717e8263
screenshot_save 00550c90 28 fb221d5df8bb21a05597358e3db3648d02840b9886b3bbb691b63910b9baa004
screenshot_save_alt 00550d8e 62 8a1e0c1256cc4e2813b3f3536b7b6ea5c9c46c79b4436c2ebcb929e342031237
password_copy 005cb744 28 b786371fd714733a4f5c68c71cdbf3dd9cd989017156cf112f0014977988c0ac
password_gate_a 006cb898 30 8e29501a5d54a1cccfef9a942a8805e0766db313a4914032ae8eff1ed7243407
password_gate_b 006cb9b6 28 3307ff3da041e5aa9b646cb2f78e249d60f331afeb4737c56d3bc0d1b59686b9'''
CALLS = [(0x758527,0x758540),(0x758578,0x758790),(0x758635,0x7587e0),
         (0x758642,0x758680),(0x75864f,0x758680),(0x75865c,0x758680),
         (0x75874d,0x758680),(0x7588bf,0x758790),(0x76117c,0x75e5c0),
         (0x75e5f0,0x758530),(0x6ca271,0x75fe50),(0x6ca31b,0x7e8f2f),
         (0x75cfc6,0x774c20),(0x774c3c,0x75fe60),(0x761143,0x75fe70),
         (0x47705c,0x6c9b90),(0x6c9c07,0x6c9a80),(0x6c9c2b,0x740980),
         (0x47709d,0x550a20),(0x550aa4,0x75cd40),(0x550ca0,0x550a40),
         (0x550ca6,0x73f0e8),(0x550d98,0x550a40),(0x550d9e,0x73f0e8),
         (0x759d39,0x758530),(0x5cb744,0x758530),(0x5cb752,0x758530),
         (0x6cb898,0x758530),(0x6cb9b6,0x758530)]


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read, literals = mapping(image)
    for line in SPANS.splitlines():
        name, va, n, digest = line.split()
        assert hashlib.sha256(read(int(va,16),int(n))).hexdigest() == digest, name
    for a,t in CALLS:
        op,rel = struct.unpack('<Bi',read(a,5))
        assert op == 0xe8 and a+5+rel == t, hex(a)
    for a,s in [(0x858c1c,'SEGA\\PHANTASY STAR UNIVERSE Illuminus\\'),
                (0x858c08,'PsuIlluminus.ini'),(0x858fe4,'DVDPC\\'),
                (0x858fbc,'BACKUP\\'),(0x858fa8,'LOG\\'),(0x858f90,'SCREENSHOT\\'),
                (0x8ee614,'CDPSU0.AFS'),(0x8ee608,'CDPSU1.AFS'),(0x859e8c,'DATA\\'),
                (0x8b4f18,'%s\\psu%d%02d%02d_%02d%02d%02d_%03d.bmp'),(0x8ee68c,'ACCOUNT')]:
        assert read(a,len(s)+1) == s.encode()+b'\0'
    assert read(0x93ff50,4) == struct.pack('<I',0x859e8c)
    assert read(0x73f0e8,6) == bytes.fromhex('ff2568348500')
    for a,sites in [(0xa6aab8,[0x75851b,0x758534,0x758809]),
                    (0xa6b1b4,[0x75901e]),(0xa6b2b8,[0x759051]),
                    (0xa6b2bc,[0x75905f]),(0xa6b3c0,[0x759092]),
                    (0x9a3af2,[])]:
        assert literals(a,True) == sites, hex(a)
    print('Paths/system: 17 spans, 29 call edges, 11 strings, 2 pointers and 6 bounded literal scans PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
