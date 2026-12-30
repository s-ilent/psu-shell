"""Actual raw row adapter and owner policies; no native game execution."""
from _repo import ROOT
from source_slice import declaration_range
import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--exe', type=Path, required=True)
parser.add_argument('--online', type=Path)
args = parser.parse_args()
profile = (ROOT/'profiles/aoti_offline.h').read_text()
block = profile.split('#define PSU_LIST_DIRECT_GUARDS ', 1)[1].split('\n#define ', 1)[0]
guards = [(int(a, 0), bytes(int(x, 0) for x in b.split(',')))
          for a, n, b in re.findall(r'\{(0x[0-9a-f]+),(\d+),\{([^}]+)\}\}', block)]
assert len(guards) == 12 and sum(len(b) for _, b in guards) == 238


def verify(path, online):
    data = path.read_bytes()
    assert hashlib.sha256(data).hexdigest() == ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd' if online else
                                               '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32')
    pe = struct.unpack_from('<I', data, 60)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    opt = pe+24
    base = struct.unpack_from('<I', data, opt+28)[0]
    sec = opt+struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<IIII', data, sec+40*i+8) for i in range(struct.unpack_from('<H', data, pe+6)[0])]

    def at(va, n):
        for _, rva, size, raw in sections:
            d = va-base-rva
            if 0 <= d and d+n <= size:
                return data[raw+d:raw+d+n]
        raise AssertionError(hex(va))

    # Relocations are explicit, not assumed identical across render builds.
    row_shift = 0x900 if online else 0
    renderer_shift = -0x3d10 if online else 0
    calls = {0x576fd7:0x71cb30, 0x576fe0:0x71d100, 0x576ff3:0x71d160, 0x576ffb:0x71d9b0,
             0x577154:0x71cb30, 0x57715d:0x71d100, 0x577170:0x71d160, 0x577178:0x71d9b0,
             0x5771a3:0x71cb30, 0x5771ac:0x71d100, 0x577249:0x71d160, 0x57725b:0x71d9b0}
    for va, expected in guards:
        buf = bytearray(expected)
        shift = row_shift if va < 0x600000 else renderer_shift
        if online:
            for call, target in calls.items():
                if va <= call and call+5 <= va+len(buf):
                    assert buf[call-va] == 0xe8
                    struct.pack_into('<i', buf, call-va+1, target+renderer_shift-(call+row_shift+5))
            if va == 0x576f23:
                struct.pack_into('<I', buf, 18, 0x57728c+row_shift)
            if va == 0x57728c:
                for i in range(5):
                    struct.pack_into('<I', buf, i*4, struct.unpack_from('<I', buf, i*4)[0]+row_shift)
            if va == 0x71d128:
                struct.pack_into('<I', buf, 2, 0x99f890)  # verified below against online bytes
        assert at(va+shift, len(buf)) == buf, (hex(va+shift), at(va+shift, len(buf)).hex(), buf.hex())
    print(f'{path.name}: {len(guards)} spans / 238 bytes, all three format/argument/cleanup boundaries PASS')


verify(args.exe, False)
if args.online:
    verify(args.online, True)

owner = (ROOT/'modules/owner_scope.inc').read_text()
owner = declaration_range(owner, 'static OwnerTransform owner_scope', 'static const u32 message_classes')
render = (ROOT/'modules/render_hooks.inc').read_text()
row = declaration_range(render, 'static int prepare_row_direct', 'static __declspec(noinline) void __cdecl hook_raw')
head = r'''
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <math.h>
#include <string.h>
typedef uint32_t u32;typedef uint8_t u8;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define OWNER_SCOPE 1
#define __declspec(x)
#define __cdecl
#include "profiles/aoti_offline.h"
#include "core/ui_scale.h"
static u32 anchor_offset_known=1,anchor_offset_active=1;
static u32 width,height,format_value=1;
#undef PSU_SCREEN_WIDTH
#undef PSU_SCREEN_HEIGHT
#undef PSU_VERTEX_FORMAT
#define PSU_SCREEN_WIDTH ((uintptr_t)&width)
#define PSU_SCREEN_HEIGHT ((uintptr_t)&height)
#define PSU_VERTEX_FORMAT ((uintptr_t)&format_value)
typedef struct {u32 owner,vtable,update_site,flags,selectable,logical;} Project;
static Project project;
static Project *find_project(u32 id){return id==1?&project:0;}
static u32 obj[0x118/4],stack[40],out[12],draw_count,forwarded,logs;
static float draw_depth;
static const void *draw_source;
static void *_AddressOfReturnAddress(void){return stack;}
static void real_draw(u32 p,const void* v,u32 n,float d){draw_count++;forwarded=p;draw_source=v;draw_depth=d;if(v&&n==4&&format_value==1)memcpy(out,v,sizeof out);}
static char *put(char*p,char*e,const char*s){return p;}
static char *put_char(char*p,char*e,char c){return p;}
static char *hex(char*p,char*e,u32 n){return p;}
static char *dec(char*p,char*e,u32 n){return p;}
static void emit(const char* area, char*p, char*e, u32 n){++logs;}
static const u32 raw_sites[]={PSU_VA_576FF3,PSU_VA_577170,PSU_VA_577249};
static u32 ui_site_index(const u32*s,u32 n,u32 site){u32 i;for(i=0;i<n&&s[i]!=site;++i);return i;}
static u8 raw_samples[3],raw_scaled_samples[3];
#include "modules/geometry_policy.inc"
'''
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    c = p/'row.c'
    c.write_text(head+owner+row+(ROOT/'tests/test_list_row_direct.c').read_text())
    for flags in [['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'row'
        subprocess.run(flags+['-fno-pie','-no-pie','-Wno-int-to-pointer-cast','-Wno-pointer-to-int-cast','-I',str(ROOT),str(c),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
