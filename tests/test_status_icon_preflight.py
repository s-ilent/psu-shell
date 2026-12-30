"""Exercise the real status-icon installer preflight against a mapped original PE.

This is not a full feature install: it executes the actual status guard block,
shared planner and one common tail staging call, without committing native writes.
"""
from _repo import ROOT as _REPO_ROOT
import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import tempfile
from source_slice import declaration_start

root = _REPO_ROOT
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--exe', type=Path)
args = parser.parse_args()
profile = (root/'profiles/aoti_offline.h').read_text()
ui = (root/'features/ui_install.inc').read_text()
core = (root/'core/patch_plan.inc').read_text()
core = core[:core.index('/* Recheck all ABI dependencies')]
start = declaration_start(ui, 'if(!check_u32(PSU_ITEM_STATUS_VTABLE+0x158')
guards = ui[start:ui.index('#endif', start)]
compact_guards = re.sub(r'\s+', '', guards)
spans = re.findall(r'^#define (PSU_STATUS_ICON_[A-Z_0-9]+) (0x[0-9a-f]+)\n#define \1_SIG \{([^}]+)\}', profile, re.M)
assert len(spans) == 43
limit = int(re.search(r'^#define PATCH_MAX_BYTES (\d+)', core, re.M)[1])
assert sum(len(raw.split(',')) for _, _, raw in spans) == 946
for label, va, raw in spans:
    assert 0 < len(raw.split(',')) <= limit, label
    assert compact_guards.count(f'!match({label},sig,COUNT(sig))') == 1, label
if args.exe is None:
    print('PASS: 43 status-icon signature spans fit the planner; --exe required for mapped preflight')
    raise SystemExit(0)
b = args.exe.read_bytes()
assert hashlib.sha256(b).hexdigest() == '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
pe = struct.unpack_from('<I', b, 0x3c)[0]
assert b[pe:pe+4] == b'PE\0\0'
nsec = struct.unpack_from('<H', b, pe+6)[0]
opt = struct.unpack_from('<H', b, pe+20)[0]
base = struct.unpack_from('<I', b, pe+24+28)[0]
size = struct.unpack_from('<I', b, pe+24+56)[0]
assert base == 0x400000 and size == 0xab0000
image = bytearray(size)
for i in range(nsec):
    _, rva, length, raw = struct.unpack_from('<IIII', b, pe+24+opt+40*i+8)
    assert raw+length <= len(b) and rva+length <= size
    image[rva:rva+length] = b[raw:raw+length]
for label, va, raw in spans:
    expected = bytes(int(x,16) for x in raw.split(','))
    off = int(va,16)-base
    assert image[off:off+len(expected)] == expected, label
patch_start = declaration_start(ui, 'static int patch_menu_tail(void)')
patch = ui[patch_start:ui.index('\n}', patch_start) + 2]
assert 'hook_menu_scope' in patch
head = r'''
#define _GNU_SOURCE
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
typedef uint32_t u32;
typedef uint8_t u8;
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define hook_menu_scope 0x20000000u
static u32 failed_address;
'''
body = r'''
int main(int argc,char **argv){
    HOST_CHECK(argc==2);
    const u32 base=0x400000, size=0xab0000;
    u8 *image=mmap((void*)(uintptr_t)base,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    HOST_CHECK(image==(void*)(uintptr_t)base);
    FILE *f=fopen(argv[1],"rb");HOST_CHECK(f);HOST_CHECK(fread(image,1,size,f)==size);HOST_CHECK(!fclose(f));
    u8 *original=malloc(size);HOST_CHECK(original);memcpy(original,image,size);
    image_base=base;image_size=size;plan_reset();plan_feature=1;
    HOST_CHECK(prepare_status()==1&&plan_count==1);
    HOST_CHECK(plan[0].site==PSU_STATUS_ICON_DISPATCH+5);
    HOST_CHECK(plan[0].length==6);
    HOST_CHECK(!memcmp(original,image,size));
    /* Enumerate actual verified planner spans (including duplicate checks
       made by pointer staging). Test each distinct address once. */
    u8 *seen=calloc(size,1);HOST_CHECK(seen);u32 n=0,total=verified_count;
    for(u32 i=0;i<verified_count;i++){
        HOST_CHECK(verified[i].length&&verified[i].length<=PATCH_MAX_BYTES);
        for(u32 j=0;j<verified[i].length;j++)seen[verified[i].site-base+j]=1;
    }
    for(u32 off=0;off<size;off++)if(seen[off]){
        plan_reset();plan_feature=1;image[off]^=1;
        HOST_CHECK(prepare_status()==-1&&plan_count==0&&failed_address==base+off);
        image[off]^=1;n++;
    }
    HOST_CHECK(!memcmp(original,image,size));
    plan_reset();plan_feature=1;HOST_CHECK(prepare_status()==1&&plan_count==1&&verified_count==total);
    printf("PASS: %u real verified spans, 1 staged common tail, %u distinct dependency-byte corruptions rejected before staging\n",total,n);
    free(seen);free(original);munmap(image,size);return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    mapped = p/'image.bin'; mapped.write_bytes(image)
    code = head + '\n#include "profiles/aoti_offline.h"\n' + core
    code += '\n'+patch+'\nstatic int prepare_status(void){\n'+guards+'\n    return patch_menu_tail()?1:-1;\n}\n'+body
    (p/'test.c').write_text(code)
    for flags in [['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'test'
        subprocess.run(flags+['-Wno-int-to-pointer-cast','-I',str(root),str(p/'test.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe),str(mapped)],check=True)
