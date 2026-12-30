"""Read-only mapped AOTI audio transaction and arithmetic tests, no native execution."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import hashlib
import re
import struct
import subprocess
import sys
import tempfile
from zipfile import ZipFile

ROOT = _REPO_ROOT
with ZipFile(sys.argv[1]) as z:
    b = z.read('PsuIlluminusOff.exe')
assert hashlib.sha256(b).hexdigest() == '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
pe = struct.unpack_from('<I', b, 60)[0]
opt = pe + 24
assert struct.unpack_from('<I', b, opt+28)[0] == 0x400000
size = struct.unpack_from('<I', b, opt+56)[0]
assert size == 0xab0000
img = bytearray(size)
headers = struct.unpack_from('<I', b, opt+60)[0]
img[:headers] = b[:headers]
sec = opt + struct.unpack_from('<H', b, pe+20)[0]
for i in range(struct.unpack_from('<H', b, pe+6)[0]):
    _, vs, va, rs, raw = struct.unpack_from('<8s4I', b, sec+40*i)
    img[va:va+rs] = b[raw:raw+rs]
install = (ROOT/'features/audio_install.inc').read_text()
sites = (ROOT/'profiles/audio_sites.h').read_text()
hooks = sorted(set(re.findall(r'\bhook_audio_\w+', install+sites)))
stubs = '\n'.join(f'#define {h} 0x{0x20000000+256*i:x}u' for i,h in enumerate(hooks))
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
#include <math.h>
#include <sys/mman.h>
typedef uint32_t u32;typedef uint8_t u8;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
static u32 failed_address,protects,flushes,fail_flush,audio_speaker_compat,audio_effects_volume;
static int VirtualProtect(void*p,u32 n,u32 mode,u32*old){*old=0x20;++protects;return 1;}
static void* GetCurrentProcess(void){return 0;}
static int FlushInstructionCache(void*p,void*s,u32 n){return ++flushes!=fail_flush;}
static void OutputDebugStringA(const char*s){}
#include "core/audio_gain.h"
#include "core/audio_speakers.h"
#include "core/patch_journal.inc"
#include "core/patch_plan.inc"
#include "profiles/audio_sites.h"
''' + stubs + '\n' + install + r'''
static void reset(void){plan_reset();image_base=0x400000;image_size=0xab0000;plan_feature=31;protects=flushes=fail_flush=0;}
int main(int argc,char**argv){
    u8*p=mmap((void*)0x400000,0xab0000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(p==(void*)0x400000);
    FILE*f=fopen(argv[1],"rb");HOST_CHECK(f&&fread(p,1,0xab0000,f)==0xab0000);fclose(f);
    u8*original=malloc(0xab0000);HOST_CHECK(original);memcpy(original,p,0xab0000);
    unsigned combinations=0;
    for(unsigned speaker=0;speaker<2;++speaker)for(unsigned gain=0;gain<=100;++gain){
        memcpy(p,original,0xab0000);reset();audio_speaker_compat=speaker;audio_effects_volume=gain;
        HOST_CHECK(prepare_audio()==1&&protects==0&&!memcmp(p,original,0xab0000));
        HOST_CHECK(plan_count==speaker+(gain==100?0:9));HOST_CHECK(commit_plan()==1);
        for(u32 i=0;i<plan_count;++i){PlannedPatch*q=&plan[i];HOST_CHECK(q->feature==31&&q->replacement[0]==0xe8);HOST_CHECK(!memcmp((void*)(uintptr_t)q->site,q->replacement,q->length));for(u32 j=5;j<q->length;++j)HOST_CHECK(q->replacement[j]==0x90);}
        ++combinations;
    }
    memcpy(p,original,0xab0000);reset();audio_speaker_compat=1;audio_effects_volume=50;HOST_CHECK(prepare_audio()==1);
    VerifiedSpan guards[16];unsigned count=verified_count;HOST_CHECK(count<=COUNT(guards));memcpy(guards,verified,count*sizeof(*guards));
    unsigned mutations=0;
    for(unsigned i=0;i<count;++i)for(unsigned j=0;j<guards[i].length;++j){
        memcpy(p,original,0xab0000);reset();p[guards[i].site-0x400000+j]^=1;
        HOST_CHECK(prepare_audio()==-1&&protects==0);++mutations;
    }
    for(unsigned i=1;i<=10;++i){memcpy(p,original,0xab0000);reset();HOST_CHECK(prepare_audio()==1);fail_flush=i;HOST_CHECK(commit_plan()==-2&&!memcmp(p,original,0xab0000));}
    memcpy(p,original,0xab0000);reset();HOST_CHECK(prepare_audio()==1);plan_feature=1;HOST_CHECK(match(PSU_AUDIO_SPEAKER_CONTEXT,original+PSU_AUDIO_SPEAKER_CONTEXT-0x400000,16));HOST_CHECK(commit_plan()==-1&&protects==0&&conflict_feature==1);
    const unsigned expected[]={2,2,1,4,2,5,6,8,8,6};
    for(unsigned raw=0;raw<256;++raw)for(unsigned geometry=0;geometry<256;++geometry)HOST_CHECK(psu_audio_speaker_channels(raw|(geometry<<16),1)==(raw<10?expected[raw]:2));
    for(unsigned gain=0;gain<=100;++gain)for(int v=-10000;v<=0;++v){int offset=gain?(int)round(2000*log10(gain/100.0)):-10000;int result=v+offset;HOST_CHECK(psu_audio_gain(v,gain)==(result<-10000?-10000:result));}
    printf("%u actual audio plans, %u signature mutations, 10 rollback faults, read/write conflict, 65536 speaker and 1010101 gain cases PASS\n",combinations,mutations);
    free(original);munmap(p,0xab0000);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    p = Path(d)
    (p/'test.c').write_text(source)
    (p/'image.bin').write_bytes(img)
    subprocess.run(['cc','-O2','-w','-I',str(ROOT),str(p/'test.c'),'-lm','-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test'),str(p/'image.bin')],check=True)
