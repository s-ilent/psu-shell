"""Exercise both actual PE layouts with shared profile dispatch and planner.
No game execution; synthetic hook destinations and mocked page protection.
"""
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
INPUTS = (
    ('PsuIlluminusOff.exe', '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', 0xab0000),
    ('PsuIlluminus.exe', '7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', 0x8be000),
)


def mapped(data, sha, size):
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I', data, 60)[0]
    opt = pe + 24
    assert struct.unpack_from('<I', data, opt+28)[0] == 0x400000
    assert struct.unpack_from('<I', data, opt+56)[0] == size
    image = bytearray(size)
    headers = struct.unpack_from('<I', data, opt+60)[0]
    image[:headers] = data[:headers]
    section = opt + struct.unpack_from('<H', data, pe+20)[0]
    for i in range(struct.unpack_from('<H', data, pe+6)[0]):
        _, _, va, rs, raw = struct.unpack_from('<8s4I', data, section+40*i)
        assert va+rs <= size and raw+rs <= len(data)
        image[va:va+rs] = data[raw:raw+rs]
    return image


SOURCE = r'''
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
#define PSU_IMAGE_BASE 0x400000u
#define PSU_IMAGE_SIZE 0xab0000u
#define FEATURE_SPATIAL_ELEVATION 10u
#define FEATURE_AUDIO_DIAGNOSTICS 11u
#define FEATURE_RENDER 3u
#define FEATURE_PRESENT_PRECISION 17u
#define PSU_PRESENT_PRECISION 1
static u32 failed_address,protects,flushes,fail_flush;
static int VirtualProtect(void*p,u32 n,u32 mode,u32*old){*old=0x20;++protects;return 1;}
static void* GetCurrentProcess(void){return 0;}
static int FlushInstructionCache(void*p,void*s,u32 n){return ++flushes!=fail_flush;}
static void OutputDebugStringA(const char*s){}
#include "core/patch_journal.inc"
#include "core/patch_plan.inc"
#include "profiles/executable_identity.h"
#define hook_spatial_elevation 0x20000000u
#define hook_spatial_start 0x20000100u
#define hook_spatial_stop 0x20000200u
#define hook_spatial_tick 0x20000300u
#define hook_online_spatial_0 0x21000000u
#define hook_online_spatial_1 0x21000100u
#define hook_online_spatial_2 0x21000200u
#define hook_online_spatial_3 0x21000300u
#define hook_online_spatial_4 0x21000400u
#define hook_online_spatial_submit 0x21000500u
#define hook_online_spatial_start 0x21000600u
#define hook_online_spatial_stop 0x21000700u
#define hook_online_spatial_tick 0x21000800u
#include "features/spatial_install.inc"
#include "features/spatial_profile_install.inc"
#define hook_audio_diag_root 0x22000000u
#define hook_audio_diag_create 0x22000100u
#define hook_audio_diag_qi 0x22000200u
#define hook_online_audio_diag_root 0x22000300u
#define hook_online_audio_diag_qi 0x22000400u
#include "features/audio_diagnostics_install.inc"
#include "features/audio_diagnostics_profile_install.inc"
static void reset(u32 size){plan_reset();image_base=PSU_IMAGE_BASE;image_size=size;plan_feature=FEATURE_SPATIAL_ELEVATION;protects=flushes=fail_flush=0;}
static unsigned run(const char *path,u32 size,PsuExecutable expected){
    u8*p=mmap((void*)PSU_IMAGE_BASE,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(p==(void*)PSU_IMAGE_BASE);
    FILE*f=fopen(path,"rb");HOST_CHECK(f&&fread(p,1,size,f)==size);fclose(f);
    u8*original=malloc(size);HOST_CHECK(original);memcpy(original,p,size);
    PsuExecutable id=psu_identify_executable(p,4096,PSU_IMAGE_BASE);HOST_CHECK(id==expected);
    u32 capabilities=psu_executable_capabilities(id);
    unsigned writes=0,mutations=0,spans=0;
    if(id==PSU_EXEC_AOTI_OFFLINE){HOST_CHECK(capabilities==~0u);writes=4;}
    else {
#ifdef PSU_ENABLE_ONLINE_SPATIAL
        HOST_CHECK(capabilities==((1u<<FEATURE_SPATIAL_ELEVATION)|(1u<<FEATURE_AUDIO_DIAGNOSTICS)));writes=9;
#else
        HOST_CHECK(capabilities==0);
#endif
    }
    /* Every unsupported selection fails without staging a write. */
    for(unsigned j=0;j<=PSU_EXEC_PSU_ONLINE;j++){
        if(j==(unsigned)id&&writes)continue;
        reset(size);HOST_CHECK(prepare_selected_spatial((PsuExecutable)j)==-1&&!plan_count&&!protects&&!memcmp(p,original,size));
        plan_feature=FEATURE_AUDIO_DIAGNOSTICS;HOST_CHECK(prepare_selected_audio_diagnostics((PsuExecutable)j)==-1&&!plan_count&&!protects&&!memcmp(p,original,size));
    }
    if(writes){
        reset(size);HOST_CHECK(prepare_selected_spatial(id)==1&&plan_count==writes&&!protects&&!memcmp(p,original,size));
        VerifiedSpan guards[160];spans=verified_count;HOST_CHECK(spans<=COUNT(guards));memcpy(guards,verified,spans*sizeof(*guards));
        HOST_CHECK(commit_plan()==1);
        for(unsigned i=0;i<writes;i++){
            u32 rel;HOST_CHECK(plan[i].feature==FEATURE_SPATIAL_ELEVATION&&plan[i].length==5);
            HOST_CHECK(plan[i].replacement[0]==(id==PSU_EXEC_AOTI_ONLINE&&i==8?0xe9:0xe8));
            memcpy(&rel,(void*)(uintptr_t)(plan[i].site+1),4);
            HOST_CHECK(plan[i].site+5+rel==(id==PSU_EXEC_AOTI_OFFLINE?0x20000000u:0x21000000u)+i*0x100u);
        }
        for(unsigned i=0;i<spans;i++)for(unsigned j=0;j<guards[i].length;j++){
            memcpy(p,original,size);reset(size);p[guards[i].site-PSU_IMAGE_BASE+j]^=1;
            HOST_CHECK(prepare_selected_spatial(id)==-1&&!plan_count&&!protects);++mutations;
        }
        for(unsigned i=1;i<=writes;i++){
            memcpy(p,original,size);reset(size);HOST_CHECK(prepare_selected_spatial(id)==1);fail_flush=i;
            HOST_CHECK(commit_plan()==-2&&!memcmp(p,original,size));
        }
    }
    printf("profile=%u capability=%08x writes=%u spans=%u mutations=%u rollback=%u PASS\n",id,capabilities,writes,spans,mutations,writes);
    if(writes){
        memcpy(p,original,size);reset(size);plan_feature=FEATURE_AUDIO_DIAGNOSTICS;
        HOST_CHECK(prepare_selected_audio_diagnostics(id)==1&&plan_count==3&&!protects);
        VerifiedSpan guards[32];unsigned count=verified_count,changes=0;HOST_CHECK(count<=COUNT(guards));memcpy(guards,verified,count*sizeof(*guards));
        HOST_CHECK(commit_plan()==1);
        const u32 lengths[]={5,9,8};
        const u32 offline[]={0x22000000u,0x22000100u,0x22000200u},online[]={0x22000300u,0x22000100u,0x22000400u};
        for(unsigned i=0;i<3;i++){
            u32 rel;HOST_CHECK(plan[i].length==lengths[i]&&plan[i].replacement[0]==0xe8&&plan[i].feature==FEATURE_AUDIO_DIAGNOSTICS);
            memcpy(&rel,(void*)(uintptr_t)(plan[i].site+1),4);
            HOST_CHECK(plan[i].site+5+rel==(id==PSU_EXEC_AOTI_OFFLINE?offline:online)[i]);
            for(unsigned j=5;j<lengths[i];++j)HOST_CHECK(plan[i].replacement[j]==0x90);
        }
        for(unsigned i=0;i<count;i++)for(unsigned j=0;j<guards[i].length;j++){
            memcpy(p,original,size);reset(size);plan_feature=FEATURE_AUDIO_DIAGNOSTICS;p[guards[i].site-PSU_IMAGE_BASE+j]^=1;
            HOST_CHECK(prepare_selected_audio_diagnostics(id)==-1&&!plan_count&&!protects);++changes;
        }
        for(unsigned i=1;i<=writes+3;i++){
            memcpy(p,original,size);reset(size);HOST_CHECK(prepare_selected_spatial(id)==1);
            plan_feature=FEATURE_AUDIO_DIAGNOSTICS;HOST_CHECK(prepare_selected_audio_diagnostics(id)==1&&plan_count==writes+3);
            fail_flush=i;HOST_CHECK(commit_plan()==-2&&!memcmp(p,original,size));
        }
        memcpy(p,original,size);reset(size);HOST_CHECK(prepare_selected_spatial(id)==1);plan_feature=FEATURE_AUDIO_DIAGNOSTICS;
        HOST_CHECK(prepare_selected_audio_diagnostics(id)==1&&commit_plan()==1&&plan_count==writes+3);
        printf("profile=%u diagnostic spans=%u mutations=%u combined writes=%u rollback=%u PASS\n",id,count,changes,writes+3,writes+3);
    }
    free(original);munmap(p,size);return writes;
}
int main(int argc,char**argv){
    HOST_CHECK(argc==3);
    HOST_CHECK(!psu_executable_capabilities(PSU_EXEC_UNKNOWN));
    HOST_CHECK(!psu_executable_capabilities(PSU_EXEC_PSU_OFFLINE));
    HOST_CHECK(!psu_executable_capabilities(PSU_EXEC_PSU_ONLINE));
    HOST_CHECK(!(psu_executable_capabilities(PSU_EXEC_PSUC)&(1u<<FEATURE_SPATIAL_ELEVATION)));
    HOST_CHECK(run(argv[1],0xab0000,PSU_EXEC_AOTI_OFFLINE)==4);
#ifdef PSU_ENABLE_ONLINE_SPATIAL
    HOST_CHECK(run(argv[2],0x8be000,PSU_EXEC_AOTI_ONLINE)==9);
#else
    HOST_CHECK(run(argv[2],0x8be000,PSU_EXEC_AOTI_ONLINE)==0);
#endif
    return 0;
}
'''

if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp, ZipFile(sys.argv[1]) as z:
        root = Path(tmp)
        inputs = []
        for name, sha, size in INPUTS:
            path = root / name
            path.write_bytes(mapped(z.read(name), sha, size))
            inputs.append(str(path))
        src = root / 'test.c'
        src.write_text(SOURCE)
        for enabled in (False, True):
            exe = root / 'test'
            flags = ['-DPSU_ENABLE_ONLINE_SPATIAL=1'] if enabled else []
            subprocess.run(['cc', '-O2', '-w', '-I', str(ROOT), *flags, str(src), '-o', str(exe)], check=True)
            subprocess.run([str(exe), *inputs], check=True)
