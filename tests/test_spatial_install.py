"""Mapped original PE transaction and synthetic native-frame tests; no game execution."""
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
#define PSU_SPATIAL_HOST_TEST 1
#include "audio/spatial/elevation_adapter.c"
#define hook_spatial_elevation 0x20000000u
#define hook_spatial_start 0x20000100u
#define hook_spatial_stop 0x20000200u
#define hook_spatial_tick 0x20000300u
#include "features/spatial_install.inc"
static void reset(void){plan_reset();image_base=0x400000;image_size=0xab0000;plan_feature=10;protects=flushes=fail_flush=0;}
static void putword(void*p,int off,u32 v){memcpy((u8*)p+off,&v,4);}
static void frames(void){
    static const struct {u32 ret;int src,polar,owner;} routes[]={
#define ENTRY(a,b,c,d) {a,b,c,d},
    PSU_SPATIAL_ROUTES(ENTRY)
#undef ENTRY
    };
    u8 *m=(u8*)mmap((void*)0x20000000,4096,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(m==(void*)0x20000000);
    u8 *caller=m+0x80,*frame=m+0x100,*owner=m+0x200;psu_spatial_vec *src=(psu_spatial_vec*)(m+0xc00);
    u32 *d=(u32*)(m+0xd00);psu_spatial_vec *v=(psu_spatial_vec*)(d+1);
    u32 expected[16];for(unsigned i=0;i<16;i++)expected[i]=0xabcdef00+i;
    expected[0]=64;memset(owner,0,0x780);putword(owner,0,PSU_SPATIAL_VTABLE);putword((void*)PSU_SPATIAL_OWNER,0,(u32)(uintptr_t)owner);
    *src=(psu_spatial_vec){0,4,3};
    unsigned checks=0;
    for(unsigned i=0;i<COUNT(routes);i++)for(unsigned fault=0;fault<11;fault++){
        memset(caller-0x30,0,0x50);memset(frame,0,16);memcpy(d,expected,64);*v=(psu_spatial_vec){0,0,5};
        putword(frame,0,(u32)(uintptr_t)caller);putword(frame,4,routes[i].ret);putword(frame,12,(u32)(uintptr_t)(caller+routes[i].polar));
        putword(caller,routes[i].src,(u32)(uintptr_t)src);putword(caller,routes[i].owner,(u32)(uintptr_t)owner);putword(owner,0,PSU_SPATIAL_VTABLE);
        switch(fault){case 1:putword(frame,4,0x76f876);break;case 2:putword(frame,12,0);break;case 3:putword(caller,routes[i].owner,0);break;case 4:putword(caller,routes[i].src,0);break;case 5:d[0]=60;break;case 6:putword(owner,0,0);break;case 7:putword(frame,0,0);break;case 8:putword(frame,4,0x76ff20);break;case 9:putword(frame,4,0x770017);break;case 10:putword(frame,4,0x12345678);break;}
        u32 before[16];memcpy(before,d,64);psu_elevation_descriptor(frame,d);
        if(!fault){HOST_CHECK(v->x==0&&v->y==4&&v->z==3);HOST_CHECK(!memcmp(d+4,before+4,48));}
        else HOST_CHECK(!memcmp(d,before,64));++checks;
    }
    munmap(m,4096);printf("%u native-shaped frame classification/fallback cases PASS\n",checks);
}
int main(int argc,char**argv){
    u8*p=mmap((void*)0x400000,0xab0000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(p==(void*)0x400000);
    FILE*f=fopen(argv[1],"rb");HOST_CHECK(f&&fread(p,1,0xab0000,f)==0xab0000);fclose(f);
    u8*original=malloc(0xab0000);HOST_CHECK(original);memcpy(original,p,0xab0000);
    reset();HOST_CHECK(prepare_spatial_elevation()==1&&plan_count==4&&protects==0&&!memcmp(p,original,0xab0000));
    HOST_CHECK(plan[0].site==PSU_SPATIAL_SUBMIT&&plan[0].length==5&&plan[0].replacement[0]==0xe8);
    VerifiedSpan guards[128];unsigned count=verified_count;HOST_CHECK(count<=COUNT(guards));memcpy(guards,verified,count*sizeof(*guards));
    HOST_CHECK(commit_plan()==1&&!memcmp((void*)PSU_SPATIAL_SUBMIT,plan[0].replacement,5));
    unsigned mutations=0;
    for(unsigned i=0;i<count;i++)for(unsigned j=0;j<guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();p[guards[i].site-0x400000+j]^=1;HOST_CHECK(prepare_spatial_elevation()==-1&&protects==0);++mutations;
    }
    for(unsigned i=1;i<=4;++i){memcpy(p,original,0xab0000);reset();HOST_CHECK(prepare_spatial_elevation()==1);fail_flush=i;HOST_CHECK(commit_plan()==-2&&!memcmp(p,original,0xab0000));}
    memcpy(p,original,0xab0000);reset();HOST_CHECK(prepare_spatial_elevation()==1);plan_feature=1;HOST_CHECK(match(PSU_SPATIAL_SUBMIT,original+PSU_SPATIAL_SUBMIT-0x400000,5));HOST_CHECK(commit_plan()==-1&&protects==0&&conflict_feature==1);
    printf("4 actual spatial patches, %u guarded spans, %u byte mutations, 4 rollback faults/read-write conflict PASS\n",count,mutations);
    frames();free(original);munmap(p,0xab0000);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/'test.c').write_text(source);(p/'image.bin').write_bytes(img)
    subprocess.run(['cc','-O2','-w','-I',str(ROOT),str(p/'test.c'),'-lm','-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test'),str(p/'image.bin')],check=True)
