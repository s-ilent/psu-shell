"""Pinned native calls and production/research selection through the actual planner.
No game code executes; mapped PE bytes and OS protection calls are host fixtures.
"""
from pathlib import Path
import argparse
import hashlib
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]

SOURCE = r'''
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <sys/mman.h>
typedef uint32_t u32; typedef uint8_t u8;
#define WORLD_LABELS 1
#include "profiles/aoti_offline.h"
#include "modules/profile_config.inc"
static u32 failed_address, protects, flushes, fail_flush;
static int VirtualProtect(void *p,u32 n,u32 mode,u32 *old){HOST_CHECK(((uintptr_t)p&4095)+n<=4096);*old=0x20;protects++;return 1;}
static void *GetCurrentProcess(void){return 0;}
static int FlushInstructionCache(void *p,void *s,u32 n){return ++flushes!=fail_flush;}
static void OutputDebugStringA(const char *s){}
#include "core/patch_journal.inc"
#include "core/patch_plan.inc"
#define hook_screen 0x20000100
#define hook_secondary 0x20000200
#define hook_telop_size 0x20000300
#define hook_offset 0x20000400
#define hook_lookup 0x20000500
#include "features/ui_trace_install.inc"
static void reset(void){plan_reset();image_base=0x400000;image_size=0xab0000;plan_feature=1;protects=flushes=fail_flush=0;}
static u32 sites[172], targets[172], hooks[172], total;
static void append(const u32 *s,u32 n,u32 target,u32 hook){for(u32 i=0;i<n;i++){sites[total]=s[i];targets[total]=target;hooks[total++]=hook;}}
static int functional(u32 s){return s==PSU_QUEST_TITLE_SIZE_SITE||s==PSU_VA_493C3B||s==PSU_VA_572B5F;}
static void verify_plan(void){
    u32 k=0;
    for(u32 i=0;i<total;i++){
        u32 site=sites[i];int selected=PSU_UI_RESEARCH_TRACE||functional(site);
        if(selected){u32 rel;HOST_CHECK(k<plan_count&&plan[k].site==site&&plan[k].length==5&&plan[k].feature==1);memcpy(&rel,plan[k].replacement+1,4);HOST_CHECK(plan[k].replacement[0]==0xe8&&site+5+rel==hooks[i]);k++;}
        else for(u32 j=0;j<verified_count;j++)HOST_CHECK(verified[j].site+verified[j].length<=site||verified[j].site>=site+5);
    }
    HOST_CHECK(k==plan_count&&k==(PSU_UI_RESEARCH_TRACE?172:3));
    HOST_CHECK(verified_count==k+2);
}
int main(int argc,char **argv){
    void *p=mmap((void*)0x400000,0xab0000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(p==(void*)0x400000);
    FILE *f=fopen(argv[1],"rb");HOST_CHECK(f&&fread(p,1,0xab0000,f)==0xab0000);fclose(f);
    append(screen_sites,COUNT(screen_sites),g_getter,hook_screen);append(secondary_sites,COUNT(secondary_sites),g_secondary,hook_secondary);
    append(offset_sites,COUNT(offset_sites),g_offset,hook_offset);append(lookup_sites,COUNT(lookup_sites),g_lookup,hook_lookup);HOST_CHECK(total==172);
    for(u32 i=0;i<total;i++){u32 rel;const u8 *b=(const u8*)(uintptr_t)sites[i];memcpy(&rel,b+1,4);HOST_CHECK(b[0]==0xe8&&sites[i]+5+rel==targets[i]);if(sites[i]==PSU_QUEST_TITLE_SIZE_SITE)hooks[i]=hook_telop_size;}
    u8 *original=malloc(0xab0000);HOST_CHECK(original);memcpy(original,p,0xab0000);
    reset();HOST_CHECK(prepare_ui_trace_sites(0)&&prepare_ui_trace_sites(1));verify_plan();HOST_CHECK(commit_plan()==1);
    for(u32 i=0;i<total;i++)if(!PSU_UI_RESEARCH_TRACE&&!functional(sites[i]))HOST_CHECK(!memcmp((void*)(uintptr_t)sites[i],original+sites[i]-0x400000,5));
    memcpy(p,original,0xab0000);
    unsigned checked=0,ignored=0;
    for(u32 i=0;i<total;i++)for(u32 j=0;j<5;j++){
        int selected=PSU_UI_RESEARCH_TRACE||functional(sites[i]);u8 *byte=(u8*)(uintptr_t)(sites[i]+j);
        reset();*byte^=1;HOST_CHECK(prepare_ui_trace_sites(0)==!selected&&!protects);*byte^=1;
        reset();HOST_CHECK(prepare_ui_trace_sites(0)&&prepare_ui_trace_sites(1));*byte^=1;
        HOST_CHECK(commit_plan()==(selected?-1:1));if(selected)HOST_CHECK(!protects);else HOST_CHECK(*byte==(u8)(original[sites[i]+j-0x400000]^1));
        memcpy(p,original,0xab0000);if(selected)checked++;else ignored++;
    }
    reset();HOST_CHECK(prepare_ui_trace_sites(0)&&prepare_ui_trace_sites(1));fail_flush=1;HOST_CHECK(commit_plan()==-2&&!journal_count&&!memcmp(p,original,0xab0000));
    printf("research=%u: %u selected sites, %u retained-byte corruptions rejected before staging/commit, %u retired-byte corruptions ignored before staging/commit, rollback PASS\n",PSU_UI_RESEARCH_TRACE,PSU_UI_RESEARCH_TRACE?172:3,checked,ignored);
    free(original);return 0;
}
'''


def map_pe(path):
    b = path.read_bytes()
    assert hashlib.sha256(b).hexdigest() == '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
    pe = struct.unpack_from('<I', b, 60)[0]
    opt = pe + 24
    size = struct.unpack_from('<I', b, opt+56)[0]
    assert size == 0xab0000
    img = bytearray(size)
    headers = struct.unpack_from('<I', b, opt+60)[0]
    img[:headers] = b[:headers]
    sec = opt + struct.unpack_from('<H', b, pe+20)[0]
    for i in range(struct.unpack_from('<H', b, pe+6)[0]):
        _, _, va, rs, raw = struct.unpack_from('<8s4I', b, sec+40*i)
        img[va:va+rs] = b[raw:raw+rs]
    return img


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        p = Path(tmp)
        (p/'fixture.c').write_text(SOURCE)
        (p/'image.bin').write_bytes(map_pe(args.exe))
        for flags in (['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']):
            for mode in (0, 1):
                subprocess.run(flags + [f'-DPSU_UI_RESEARCH_TRACE={mode}', '-fPIE', '-pie', '-Wno-int-to-pointer-cast', '-I', str(ROOT), str(p/'fixture.c'), '-o', str(p/'test')], check=True)
                subprocess.run([str(p/'test'), str(p/'image.bin')], check=True)
