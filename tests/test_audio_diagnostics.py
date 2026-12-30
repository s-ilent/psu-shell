"""Mapped original PE diagnostics transaction tests; no game execution."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import hashlib, struct, subprocess, sys, tempfile
from zipfile import ZipFile
ROOT=_REPO_ROOT
with ZipFile(sys.argv[1]) as z: b=z.read('PsuIlluminusOff.exe')
assert hashlib.sha256(b).hexdigest()=='97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
pe=struct.unpack_from('<I',b,60)[0];opt=pe+24
assert struct.unpack_from('<I',b,opt+28)[0]==0x400000
size=struct.unpack_from('<I',b,opt+56)[0];assert size==0xab0000
img=bytearray(size);n=struct.unpack_from('<I',b,opt+60)[0];img[:n]=b[:n]
sec=opt+struct.unpack_from('<H',b,pe+20)[0]
for i in range(struct.unpack_from('<H',b,pe+6)[0]):
    _,vs,va,rs,raw=struct.unpack_from('<8s4I',b,sec+40*i);img[va:va+rs]=b[raw:raw+rs]
source=r'''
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
#define hook_audio_diag_root 0x20000000u
#define hook_audio_diag_create 0x20000100u
#define hook_audio_diag_qi 0x20000200u
#include "features/audio_diagnostics_install.inc"
static void reset(void){plan_reset();image_base=0x400000;image_size=0xab0000;plan_feature=11;protects=flushes=fail_flush=0;}
int main(int argc,char**argv){
    u8*p=mmap((void*)0x400000,0xab0000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(p==(void*)0x400000);
    FILE*f=fopen(argv[1],"rb");HOST_CHECK(f&&fread(p,1,0xab0000,f)==0xab0000);fclose(f);
    u8*original=malloc(0xab0000);HOST_CHECK(original);memcpy(original,p,0xab0000);
    reset();HOST_CHECK(prepare_audio_diagnostics()==1&&plan_count==3&&protects==0&&!memcmp(p,original,0xab0000));
    VerifiedSpan guards[32];unsigned count=verified_count;HOST_CHECK(count<=COUNT(guards));memcpy(guards,verified,count*sizeof(*guards));
    HOST_CHECK(commit_plan()==1);
    const u32 sites[]={PSU_AUDIO_DIAG_ROOT_SITE,PSU_AUDIO_DIAG_CREATE_SITE,PSU_AUDIO_DIAG_QI_SITE};const u32 lengths[]={5,9,8};
    for(unsigned i=0;i<3;++i){HOST_CHECK(plan[i].site==sites[i]&&plan[i].length==lengths[i]&&plan[i].replacement[0]==0xe8);HOST_CHECK(!memcmp((void*)(uintptr_t)sites[i],plan[i].replacement,lengths[i]));for(unsigned j=5;j<lengths[i];++j)HOST_CHECK(plan[i].replacement[j]==0x90);}
    unsigned mutations=0;
    for(unsigned i=0;i<count;i++)for(unsigned j=0;j<guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();p[guards[i].site-0x400000+j]^=1;HOST_CHECK(prepare_audio_diagnostics()==-1&&protects==0);++mutations;
    }
    for(unsigned i=1;i<=3;++i){memcpy(p,original,0xab0000);reset();HOST_CHECK(prepare_audio_diagnostics()==1);fail_flush=i;HOST_CHECK(commit_plan()==-2&&!memcmp(p,original,0xab0000));}
    memcpy(p,original,0xab0000);reset();HOST_CHECK(prepare_audio_diagnostics()==1);plan_feature=1;HOST_CHECK(match(PSU_AUDIO_DIAG_CREATE_SITE,original+PSU_AUDIO_DIAG_CREATE_SITE-0x400000,9));HOST_CHECK(commit_plan()==-1&&protects==0&&conflict_feature==1);
    printf("3 audio diagnostic patches, %u guarded spans, %u byte mutations, 3 rollback faults/read-write conflict PASS\n",count,mutations);
    free(original);munmap(p,0xab0000);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/'test.c').write_text(source);(p/'image.bin').write_bytes(img)
    subprocess.run(['cc','-O2','-w','-I',str(ROOT),str(p/'test.c'),'-lm','-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test'),str(p/'image.bin')],check=True)
