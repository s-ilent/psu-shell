"""Exercise the actual scene installer and transaction on a mapped original PE.
No native game code runs; the three hook destinations are inert test addresses.
"""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--exe', type=Path, required=True)
args = parser.parse_args()
profile = (root/'profiles/aoti_offline.h').read_text()
profile = profile[profile.index('#define PSU_SCENE_SLOT_ZERO'):]
ui = (root/'features/ui_install.inc').read_text()
ui = ui[ui.index('static int verify_scene_camera'):ui.index('static int prepare_ui')]
plan = (root/'core/patch_plan.inc').read_text()
journal = (root/'core/patch_journal.inc').read_text()
raw = args.exe.read_bytes()
assert hashlib.sha256(raw).hexdigest() == '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
p = struct.unpack_from('<I', raw, 60)[0]
assert raw[p:p+4] == b'PE\0\0'
base, size = (struct.unpack_from('<I', raw, p+24+off)[0] for off in (28,56))
assert (base,size) == (0x400000,0xab0000)
image = bytearray(size)
for i in range(struct.unpack_from('<H',raw,p+6)[0]):
    sec = p+24+struct.unpack_from('<H',raw,p+20)[0]+40*i
    _, rva, n, offset = struct.unpack_from('<IIII',raw,sec+8)
    assert offset+n<=len(raw) and rva+n<=size
    image[rva:rva+n] = raw[offset:offset+n]
spans = re.findall(r'\{(0x[0-9a-f]+),(\d+),\{([^}]+)\}\}',profile)
assert len(spans)==58
for va,n,h in spans:
    off=int(va,16)-base
    sig=bytes(int(x,16) for x in h.split(','))
    assert len(sig)==int(n)<=32 and image[off:off+len(sig)]==sig,va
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
#define hook_scene_projection 0x20000000u
#define hook_scene_copy_dirty 0x20000100u
#define hook_scene_publish 0x20000200u
#define hook_scene_refresh 0x20000300u
static u32 failed_address,protects,flushes,fail_flush,fail_protect;
static u32 protections[4096];
static int VirtualProtect(void *p,u32 n,u32 mode,u32 *old){
    u32 index=((uintptr_t)p-0x400000)>>12;
    HOST_CHECK(index<COUNT(protections)&&((uintptr_t)p&4095)+n<=4096);
    *old=protections[index];if(++protects==fail_protect)return 0;
    protections[index]=mode;return 1;
}
static void *GetCurrentProcess(void){return 0;}
static int FlushInstructionCache(void *p,void *s,u32 n){return ++flushes!=fail_flush;}
static void OutputDebugStringA(const char*s){}
'''
body = r'''
static void reset(void){
    HOST_CHECK(!journal_count);plan_reset();image_base=0x400000;image_size=0xab0000;
    plan_feature=1;protects=flushes=fail_flush=fail_protect=0;
    for(u32 i=0;i<COUNT(protections);i++)protections[i]=(i&1)?0x20:2;
}
static int prepare(void){return verify_scene_camera()&&stage_scene_camera();}
static int prepare_live(int highfps){return verify_scene_camera()&&verify_scene_camera_live(highfps)&&stage_scene_camera()&&stage_scene_camera_live();}
int main(int argc,char**argv){
    HOST_CHECK(argc==2);const u32 base=0x400000,size=0xab0000;
    u8 *image=mmap((void*)(uintptr_t)base,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    HOST_CHECK(image==(void*)(uintptr_t)base);
    FILE *f=fopen(argv[1],"rb");HOST_CHECK(f&&fread(image,1,size,f)==size&&!fclose(f));
    u8 *original=malloc(size),*expected=malloc(size),*seen=calloc(size,1);HOST_CHECK(original&&expected&&seen);
    memcpy(original,image,size);reset();HOST_CHECK(prepare()&&plan_count==3&&verified_count==59);
    const u32 sites[]={PSU_SCENE_PROJECTION_CALL,PSU_SCENE_COPY_DIRTY_SITE,PSU_SCENE_PUBLISH_SITE};
    const u32 hooks[]={hook_scene_projection,hook_scene_copy_dirty,hook_scene_publish};
    memcpy(expected,original,size);
    for(u32 i=0;i<3;i++){
        const PlannedPatch *p=&plan[i];u32 rel;
        HOST_CHECK(p->site==sites[i]&&p->length==i+5&&p->feature==1);
        HOST_CHECK(!memcmp(p->expected,original+p->site-base,p->length));
        HOST_CHECK(p->replacement[0]==0xe8);memcpy(&rel,p->replacement+1,4);
        HOST_CHECK(p->site+5+rel==hooks[i]);
        for(u32 j=5;j<p->length;j++)HOST_CHECK(p->replacement[j]==0x90);
        memcpy(expected+p->site-base,p->replacement,p->length);
    }
    for(u32 i=0;i<verified_count;i++)for(u32 j=0;j<verified[i].length;j++)seen[verified[i].site-base+j]=1;
    HOST_CHECK(!memcmp(original,image,size));u32 count=0;
    for(u32 off=0;off<size;off++)if(seen[off]){
        reset();image[off]^=1;HOST_CHECK(!prepare()&&plan_count==0&&protects==0&&failed_address==base+off);image[off]^=1;count++;
        reset();HOST_CHECK(prepare());image[off]^=1;HOST_CHECK(commit_plan()==-1&&protects==0);image[off]^=1;
    }
    HOST_CHECK(count==1530&&!memcmp(original,image,size));
    /* Same-owner radar dependency overlaps the scene call: permitted. A
       competing owner with that same read receipt must prevent all writes. */
    for(u32 owner=1;owner<=2;owner++){
        reset();plan_feature=owner;HOST_CHECK(match(0x489b20,original+0x489b20-base,32));plan_feature=1;HOST_CHECK(prepare());
        HOST_CHECK(commit_plan()==(owner==1?1:-1));
        HOST_CHECK(!memcmp(image,owner==1?expected:original,size));
        if(owner==2)HOST_CHECK(protects==0&&conflict_feature==2);
        memcpy(image,original,size);
    }
    for(u32 kind=0;kind<2;kind++)for(u32 n=1;n<=(kind?6:3);n++){
        reset();HOST_CHECK(prepare());if(kind)fail_protect=n;else fail_flush=n;
        HOST_CHECK(commit_plan()==-2&&!memcmp(image,original,size)&&!journal_count);
        for(u32 i=0;i<COUNT(protections);i++)HOST_CHECK(protections[i]==((i&1)?0x20:2));
    }
    reset();HOST_CHECK(prepare()&&commit_plan()==1&&!memcmp(image,expected,size));
    printf("PASS: 59 checked spans, 3 writes (18 bytes), %u preflight and %u commit-time corruptions, same/other-owner dependency, 9 rollback failures\n",count,count);
    memcpy(image,original,size);reset();HOST_CHECK(prepare_live(0)&&plan_count==4);
    HOST_CHECK(plan[3].site==PSU_SCENE_REFRESH_SITE&&plan[3].length==5&&plan[3].feature==1);
    memcpy(expected+PSU_SCENE_REFRESH_SITE-base,plan[3].replacement,5);
    u32 additional=0;
    for(u32 i=0;i<verified_count;i++)for(u32 j=0;j<verified[i].length;j++){
        u32 off=verified[i].site-base+j;
        if(!seen[off]){seen[off]=2;additional++;}
    }
    HOST_CHECK(additional==97);
    for(u32 off=0;off<size;off++)if(seen[off]==2){
        reset();image[off]^=1;HOST_CHECK(!prepare_live(0)&&plan_count==0&&protects==0);image[off]^=1;
        reset();HOST_CHECK(prepare_live(0));image[off]^=1;HOST_CHECK(commit_plan()==-1&&protects==0);image[off]^=1;
    }
    for(u32 b=0;b<2;b++){
        reset();HOST_CHECK(prepare_live(b));plan_feature=8;
        HOST_CHECK(check_call(PSU_SCENE_APPLY_CALL,PSU_SCENE_APPLY_TARGET)&&patch_call(PSU_SCENE_APPLY_CALL,0x20000400u));
        HOST_CHECK(commit_plan()==(b?1:-1));
        if(!b)HOST_CHECK(protects==0&&!memcmp(image,original,size)&&conflict_feature==1);
        else HOST_CHECK(plan_count==5);
        memcpy(image,original,size);
    }
    for(u32 kind=0;kind<2;kind++)for(u32 n=1;n<=(kind?8:4);n++){
        reset();HOST_CHECK(prepare_live(0));if(kind)fail_protect=n;else fail_flush=n;
        HOST_CHECK(commit_plan()==-2&&!memcmp(image,original,size)&&!journal_count);
        for(u32 i=0;i<COUNT(protections);i++)HOST_CHECK(protections[i]==((i&1)?0x20:2));
    }
    reset();HOST_CHECK(prepare_live(0)&&commit_plan()==1&&!memcmp(image,expected,size));
    printf("PASS: 4 prepared scene writes, %u additional preflight and commit-time byte mutations, B publication ownership split, 12 rollback failures\n",additional);
    free(seen);free(expected);free(original);munmap(image,size);return 0;
}
'''
with tempfile.TemporaryDirectory() as temp:
    t=Path(temp)
    (t/'mapped.bin').write_bytes(image)
    (t/'test.c').write_text(head+profile+journal+plan+ui+body)
    for compiler,flags in [('cc',['-O2']),('clang',['-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all'])]:
        exe=t/'test'
        subprocess.run([compiler,'-Wno-int-to-pointer-cast',*flags,str(t/'test.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe),str(t/'mapped.bin')],check=True)
