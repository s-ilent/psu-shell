"""Actual project registry, destructor adapter and mapped-PE preflight."""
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
source = (root/'modules/projects.inc').read_text()
registry = source[declaration_start(source, 'typedef struct {u32 project,flags'):source.index('/* Level-up projects can coexist')]
adapter = source[source.index('/* CProject deleting destructor'):source.index('/* Text input is global')]
profile = (root/'profiles/aoti_offline.h').read_text()
ui = (root/'features/ui_install.inc').read_text()
core = (root/'core/patch_plan.inc').read_text().split('/* Recheck all ABI dependencies')[0]
guards = ui[ui.index('/* CProject lifetime dependencies. */'):ui.index('/* End CProject lifetime dependencies. */')]
patch_start = declaration_start(ui, 'if(!patch_call(PSU_CSD_PROJECT_DESTROY_CALL,')
patch = ui[patch_start:ui.index(';', patch_start) + 1]
spans = re.findall(r'^#define (PSU_CSD_LIFETIME_[A-Z_]+) (0x[0-9a-f]+)\n#define \1_SIG \{([^}]+)\}', profile, re.M)
assert len(spans) == 8
limit = int(re.search(r'^#define PATCH_MAX_BYTES (\d+)', core, re.M)[1])
for label, _, raw in spans:
    assert 0 < len(raw.split(',')) <= limit
    assert re.sub(r'\s+', '', guards).count(f'!match({label},sig,COUNT(sig))') == 1
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p/'registry.inc').write_text(registry)
    (p/'adapter.inc').write_text(adapter)
    compilers = [['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]
    for flags in compilers:
        exe = p/'registry'
        subprocess.run(flags+['-I',str(p),str(root/'tests/test_project_registry.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    (p/'probe.c').write_text('''typedef unsigned int u32;
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define WORLD_DIALOGUE 1
#define OWNER_SCOPE 1
#define PSU_CSD_PROJECT_DESTRUCT 0x784d70
#include "registry.inc"
static u32 creation_project,creation_owner;
static struct {u32 wrapper,project,w,h;float x,y;} levelup_pending;
#include "adapter.inc"
void *exports[]={(void*)hook_project_destroy,(void*)remember_project,(void*)find_project};
''')
    obj = p/'probe.obj'
    subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/O2','/GS-','/c',str(p/'probe.c'),'/Fo'+str(obj)],check=True)
    asm = subprocess.check_output(['objdump','-d','-Mintel',str(obj)],text=True)
    block = asm.split('<@hook_project_destroy@8>:')[1].split('\n\n')[0]
    assert '0x784d70' in block and re.search(r'jmp\s+eax',block),block
    print('PASS: x86 fastcall adapter tail forwards original ECX destructor')
    if not args.exe:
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
    def at(va,n): return image[va-base:va-base+n]
    for label, va, raw in spans:
        expected = bytes(int(x,16) for x in raw.split(','))
        assert at(int(va,16),len(expected)) == expected,label
    assert struct.unpack('<2I',at(0x8ad2b4,8)) == (0x912734,0x4933d0)
    assert struct.unpack('<5I',at(0x912734,20)) == (0,0,0,0x9a82a4,0x912748)
    assert at(0x9a82ac,24) == b'.?AVCProject@CSD@Chao@@\0'
    print('PASS: 8 native spans and exact CProject RTTI')
    (p/'image.bin').write_bytes(image)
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
#define hook_project_destroy 0x20000000u
static u32 failed_address;
'''
    body = r'''
int main(int argc,char **argv){
    HOST_CHECK(argc==2);
    const u32 base=0x400000,size=0xab0000;
    u8 *image=mmap((void*)(uintptr_t)base,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    HOST_CHECK(image==(void*)(uintptr_t)base);
    FILE *f=fopen(argv[1],"rb");HOST_CHECK(f);HOST_CHECK(fread(image,1,size,f)==size);HOST_CHECK(!fclose(f));
    u8 *original=malloc(size);HOST_CHECK(original);memcpy(original,image,size);
    image_base=base;image_size=size;plan_reset();plan_feature=1;
    HOST_CHECK(prepare_lifetime()==1&&plan_count==1&&plan[0].site==PSU_CSD_PROJECT_DESTROY_CALL&&plan[0].length==5);
    HOST_CHECK(!memcmp(image,original,size));
    u8 *seen=calloc(size,1);HOST_CHECK(seen);u32 n=0,total=verified_count;
    for(u32 i=0;i<verified_count;i++)for(u32 j=0;j<verified[i].length;j++)seen[verified[i].site-base+j]=1;
    for(u32 off=0;off<size;off++)if(seen[off]){
        plan_reset();plan_feature=1;image[off]^=1;
        HOST_CHECK(prepare_lifetime()==-1&&plan_count==0&&failed_address==base+off);
        image[off]^=1;n++;
    }
    HOST_CHECK(!memcmp(image,original,size));plan_reset();plan_feature=1;
    HOST_CHECK(prepare_lifetime()==1&&plan_count==1&&verified_count==total);
    printf("PASS: %u planner spans, one staged call, %u distinct corruptions rejected\n",total,n);
    free(seen);free(original);munmap(image,size);return 0;
}
'''
    code = head+'\n#include "profiles/aoti_offline.h"\n'+core
    code += '\nstatic int prepare_lifetime(void){\n'+guards+patch+'\n    return 1;\nrollback:\n    return -1;\n}\n'+body
    (p/'preflight.c').write_text(code)
    for flags in compilers:
        exe=p/'preflight'
        subprocess.run(flags+['-Wno-int-to-pointer-cast','-I',str(root),str(p/'preflight.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe),str(p/'image.bin')],check=True)
