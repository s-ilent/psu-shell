"""Mapped real online PE; shared checked planner, no game execution."""
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
with ZipFile(sys.argv[1]) as z:
    data = z.read('PsuIlluminus.exe')
assert hashlib.sha256(data).hexdigest() == '7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd'
pe = struct.unpack_from('<I', data, 60)[0]
opt = pe+24
assert struct.unpack_from('<I', data, opt+28)[0] == 0x400000
size = struct.unpack_from('<I', data, opt+56)[0]
assert size == 0x8be000
image = bytearray(size)
headers = struct.unpack_from('<I', data, opt+60)[0]
image[:headers] = data[:headers]
sec = opt+struct.unpack_from('<H', data, pe+20)[0]
for i in range(struct.unpack_from('<H', data, pe+6)[0]):
    _, vs, va, rs, raw = struct.unpack_from('<8s4I', data, sec+40*i)
    assert va+rs <= size
    image[va:va+rs] = data[raw:raw+rs]

source = r'''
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
typedef uint32_t u32;typedef uint8_t u8;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
static u32 failed_address,protects,flushes,fail_flush;
static int VirtualProtect(void*p,u32 n,u32 mode,u32*old){*old=0x20;++protects;return 1;}
static void* GetCurrentProcess(void){return 0;}
static int FlushInstructionCache(void*p,void*s,u32 n){return ++flushes!=fail_flush;}
static void OutputDebugStringA(const char*s){}
#include "core/patch_journal.inc"
#include "core/patch_plan.inc"
#include "profiles/audio_online_install.inc"
static const u32 targets[]={0x20000000,0x20000100,0x20000200,0x20000300,0x20000400,0x20000500,0x20000600,0x20000700,0x20000800};
static void reset(void){plan_reset();image_base=0x400000;image_size=0x8be000;plan_feature=10;protects=flushes=fail_flush=0;}
int main(int argc,char**argv){
    u8*p=mmap((void*)0x400000,0x8be000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(p==(void*)0x400000);
    FILE*f=fopen(argv[1],"rb");HOST_CHECK(f&&fread(p,1,0x8be000,f)==0x8be000);fclose(f);
    u8*original=malloc(0x8be000);HOST_CHECK(original);memcpy(original,p,0x8be000);
    reset();HOST_CHECK(prepare_online_spatial(targets)==1&&plan_count==9&&protects==0&&!memcmp(p,original,0x8be000));
    VerifiedSpan guards[128];unsigned count=verified_count;HOST_CHECK(count<=COUNT(guards));memcpy(guards,verified,count*sizeof(*guards));
    HOST_CHECK(commit_plan()==1);
    for(unsigned i=0;i<9;i++){
        u32 rel;HOST_CHECK(plan[i].site==online_spatial_sites[i].site&&plan[i].length==5&&plan[i].replacement[0]==(i==8?0xe9:0xe8));
        memcpy(&rel,(void*)(uintptr_t)(plan[i].site+1),4);HOST_CHECK(plan[i].site+5+rel==targets[i]);
    }
    unsigned mutations=0;
    for(unsigned i=0;i<count;i++)for(unsigned j=0;j<guards[i].length;j++){
        memcpy(p,original,0x8be000);reset();p[guards[i].site-0x400000+j]^=1;HOST_CHECK(prepare_online_spatial(targets)==-1&&plan_count==0&&protects==0);++mutations;
    }
    for(unsigned fail=1;fail<=9;fail++){
        memcpy(p,original,0x8be000);reset();HOST_CHECK(prepare_online_spatial(targets)==1);fail_flush=fail;HOST_CHECK(commit_plan()==-2&&!memcmp(p,original,0x8be000));
    }
    memcpy(p,original,0x8be000);reset();HOST_CHECK(prepare_online_spatial(targets)==1);plan_feature=1;HOST_CHECK(match(online_spatial_sites[0].site,online_spatial_sites[0].bytes,5));HOST_CHECK(commit_plan()==-1&&protects==0&&conflict_feature==1);
    reset();u32 missing[9];memcpy(missing,targets,sizeof(missing));missing[2]=0;HOST_CHECK(prepare_online_spatial(missing)==-1&&plan_count==0&&protects==0);
    printf("9 online CALL/JMP patches, %u guard spans, %u mutation cases, 9 rollback faults, conflict/null-target PASS\n",count,mutations);
    free(original);munmap(p,0x8be000);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    p = Path(d)
    (p/'test.c').write_text(source)
    (p/'image.bin').write_bytes(image)
    subprocess.run(['cc', '-O2', '-w', '-I', str(ROOT), str(p/'test.c'), '-o', str(p/'test')], check=True)
    subprocess.run([str(p/'test'), str(p/'image.bin')], check=True)
