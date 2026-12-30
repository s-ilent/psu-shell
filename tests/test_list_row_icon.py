"""Test the actual row icon enqueue adapter on native safe-area coordinates."""
from _repo import ROOT
from source_slice import declaration_range
import argparse
import hashlib
import struct
import subprocess
import tempfile
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--exe', type=Path)
args = parser.parse_args()
if args.exe:
    data = args.exe.read_bytes()
    assert hashlib.sha256(data).hexdigest() == '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
    pe = struct.unpack_from('<I', data, 60)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I', data, pe+52)[0]
    count = struct.unpack_from('<H', data, pe+6)[0]
    opt = struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<IIII', data, pe+24+opt+40*i+8) for i in range(count)]
    def at(va, n):
        for _, rva, size, raw in sections:
            off = va-base-rva
            if 0 <= off and off+n <= size:
                return data[raw+off:raw+off+n]
        raise AssertionError(hex(va))
    for site, target in [(0x57e094, 0x576c30), (0x576d88, 0x5c0b60)]:
        op, rel = struct.unpack('<Bi', at(site, 5))
        assert op == 0xe8 and site+5+rel == target
    # The row graphics helper forwards the native cast origin and clip,
    # and the existing enqueue path supplies the 48-byte stack record.
    assert at(0x57e08c, 13) == bytes.fromhex('518b4c2434525051e8978bffff')
    assert at(0x576d75, 24) == bytes.fromhex('d94424488d442414d8c150894c241cd95c2420e8d39d0400')
    for site in (0x576e24, 0x576ea0, 0x576f1a):
        assert at(site, 2) == b'\xf3\xa5'
    print('Native row edges, enqueue record and three separate inline copies PASS')

geometry = (ROOT/'modules/geometry_policy.inc').read_text()
menu = declaration_range(geometry, 'static int menu_delta', 'static int menu_family')
owner = declaration_range(geometry, 'typedef struct {u32 kind,w,h;float dx,dy;} OwnerTransform;',
                          'static u32 map_large_icon_records')
owner = owner[:owner.index('static int physical_anchor_transform')] + owner[owner.index('static int safe_area_transform'):]
map_menu = declaration_range(geometry, 'static int map_menu_icon', 'static int large_map_rect')
source = (ROOT/'modules/menu_and_world.inc').read_text()
prepare = declaration_range(source, 'static __declspec(noinline) const u32* __cdecl prepare_list_icon',
                            'static __declspec(naked) void hook_list_icon')
head = r'''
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
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
#define OWNER_SCOPE 1
#define __declspec(x)
#define __cdecl
#include "core/ui_scale.h"
#define PSU_VA_57E099 0x57e099
#define PSU_LOBBY_ACTION_VTABLE 0x8bbec4
static u32 width, height, anchor_offset_known=1, anchor_offset_active=1, list_icon_copy[12], list_icon_samples=24;
#define PSU_SCREEN_WIDTH ((uintptr_t)&width)
#define PSU_SCREEN_HEIGHT ((uintptr_t)&height)
static int selectable_owner(u32 owner){return owner==1;}
static char *put(char*p,char*e,const char*s){return p;}
static char *hex(char*p,char*e,u32 n){return p;}
static char *dec(char*p,char*e,u32 n){return p;}
static void emit(const char* area, char*p, char*e, u32 n){}
'''
# The special lobby branch is not changed in this patch. The mock refuses
# lobby provenance; ordinary owner identity is controlled by the fixture.
mock = r'''
typedef struct {u32 owner;} Project;
static OwnerTransform owner_scope;
#define PSU_GENERIC_WINDOW_DRAW_SITE 0x5737ca
static Project *find_project(u32 id){return 0;}
static int owner_lobby_transform(Project*q,u32 site,u32 w,u32 h,OwnerTransform*t){return 0;}
'''
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    c = p/'row.c'
    c.write_text(head+menu+owner+map_menu+mock+prepare+(ROOT/'tests/test_list_row_icon.c').read_text())
    for flags in [['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'row'
        subprocess.run(flags+['-Wno-int-to-pointer-cast','-I',str(ROOT),str(c),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
