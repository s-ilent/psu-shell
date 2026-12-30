"""Read-only receipts for native BACKUP_PATH and local save storage."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import hashlib
from pathlib import Path
import struct
import sys
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from verify_settings_native import mapped, OFF_SHA

SPANS = [
    (0x75e62d, 24, '25187b515405093ebcb7cc65038fa8f92d392dacc07a054901a03654990efbaa'),
    (0x774c20, 0xaf, '9ef44f9c3e105cf9868281a00caf87dd3a580bd9bbc8da0d56dc2cb459a250ae'),
    (0x75cf9e, 0x4e, '95be8b97534438a9625e6f1f28b37f3ab9eba963ea762f0b800aa887b42ced81'),
    (0x76d079, 0x4b, '8d339b66f30e4c66798854c22243c829b2012a360e75be320dcfae1e5888b240'),
    (0x5d86f9, 17, '10da2fd8cd9c25e96fdaecdca878bbcefce7ac1aae40a40e134dcfcac2c7c522'),
    (0x75d0e0, 0x8e, '9379378337e34a589ede9e6e911595afaca2af936274511ab8d9b2daf32c6afb'),
    (0x75d410, 0x20b, '45e5d608bec17a8d7fb5cb52e653d8859e84cc269a85eab87f3ff78e87f8ba3e'),
    (0x75d620, 0x76, '599ec64db83cdc70015b0983bd9e716d9433bba5c1a75d76fff18df3b69d3596'),
    (0x75d760, 0x172, '88aebf339f92d12dfe3ea33853a631a06700b31ff96aa8c929dc01638e1cc66a'),
    (0x75d8e0, 0x235, 'a9502fe834d3ccc8eaa467c37f508c0bca195b8641bb3f0af343162018389274'),
    (0x75dc66, 0x9b, '7e72bef993349ba2ef3f6acd077668543d90b28bcbfb606a4cf935c81edf3615'),
    (0x5dee90, 0x3d, '5855e86d0d6d37a1c236c7d1e75ffda40d25f69803e3260e9be0772b4c691b8b'),
    (0x5df1d0, 0x18, '786f6a0407cec1c9586e4795d7928c6f1618861c70029fc3f6fba2c5cf4bb162'),
]
CALLS = [(0x75e640,0x7e8350),(0x774c3c,0x75fe60),(0x774c46,0x7e8350),
         (0x75cfc6,0x774c20),(0x76d09e,0x75cf80),(0x475ed4,0x75cf80),
         (0x465641,0x5db330),(0x474d91,0x5db330),(0x5db476,0x5d8610),
         (0x5d8705,0x76d040),(0x5d89ef,0x76d330),(0x76d395,0x75d230),
         (0x5d8f2a,0x76d480),(0x76d4e5,0x75d320),(0x75d12b,0x75d410),
         (0x75d13f,0x75d760),(0x75d149,0x75d8e0),(0x75d4c1,0x7e8f2f),
         (0x75d7d0,0x7e8f2f),(0x75d99a,0x7e8f2f),(0x75d590,0x75d620),
         (0x75d837,0x75d620),(0x75da8b,0x75d620)]


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    for addr,n,digest in SPANS:
        assert hashlib.sha256(read(addr,n)).hexdigest() == digest, hex(addr)
    for site,target in CALLS:
        op,rel = struct.unpack('<Bi',read(site,5))
        assert op==0xe8 and site+5+rel==target, hex(site)
    def u(a):
        return struct.unpack('<I',read(a,4))[0]
    for vtable,name in [(0x8c2fbc,'TMemoryCardSaveTask'),(0x8c2e94,'TMemoryCardLoadTask'),
                        (0x8c31c4,'TGameMemoryCardResource'),(0x8c32f4,'TPatchMemoryCardResource')]:
        col=u(vtable-4)
        assert read(col,12)==bytes(12)
        expected=('.?AV'+name+'@@').encode()+b'\0'
        assert read(u(col+12)+8,len(expected))==expected
    assert u(0x8c31c4+8)==0x5dee90 and u(0x8c32f4+8)==0x5df1d0
    for addr,s in [(0x8c32a4,'illuminusgame'),(0x8c32b4,'psugame'),(0x8c3338,'psu_system'),
                   (0x859ce4,'.bak'),(0x859cec,'%s%02d'),(0x8ad558,'wb'),(0x8ad55c,'rb')]:
        assert read(addr,len(s)+1)==s.encode()+b'\0'
    assert read(0x75d988,6)==bytes.fromhex('ff1524318500')
    assert struct.unpack('<6I',read(0x75d16e,24))==(0x75d128,0x75d132,0x75d13c,0x75d146,0x75d150,0x75d15a)
    print('Save storage: 13 spans, 23 direct calls, 4 RTTI identities, 7 strings, filename slots, CopyFileA and dispatch table PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
