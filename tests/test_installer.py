"""Exercise the actual patch journal with mocked page protection and byte buffers."""
import _repo  # Shared tool import paths
from source_view import source
from pathlib import Path
import subprocess,tempfile
s=source(); body=s[s.index('/* Journal before modifying'):s.index('/* Shared startup patch plan')]
head='''#include <stdint.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdio.h>
typedef uintptr_t u32;typedef unsigned char u8;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
static u32 failed_address, fail_at, protect_calls, flush_calls, fail_flush, protection=0x20;
static int VirtualProtect(void *p,u32 n,u32 mode,u32 *old){ (void)p;(void)n;(void)mode;*old=protection;if(++protect_calls==fail_at)return 0;protection=mode;return 1; }
static void* GetCurrentProcess(void){return 0;}
static int FlushInstructionCache(void *p,void *s,u32 n){(void)p;(void)s;(void)n;return ++flush_calls!=fail_flush;}
static void OutputDebugStringA(const char*s){(void)s;}
'''
main='''
int main(void){
    _Alignas(32) u8 buf[12]={1,2,3,4,5,6,7,8,9,10,11,12};u8 a[6]={9,8,7,6,5,4};u32 i;
    HOST_CHECK(write_patch((u32)buf,a,6));HOST_CHECK(write_patch((u32)(buf+6),a,5));HOST_CHECK(journal_count==2);
    HOST_CHECK(buf[0]==9&&buf[6]==9&&buf[11]==12);HOST_CHECK(rollback_patches());for(i=0;i<12;i++)HOST_CHECK(buf[i]==i+1);
    protect_calls=0;fail_at=3;HOST_CHECK(write_patch((u32)buf,a,6));HOST_CHECK(!write_patch((u32)(buf+6),a,5));HOST_CHECK(journal_count==1);HOST_CHECK(failed_address==(u32)(buf+6));HOST_CHECK(rollback_patches());for(i=0;i<12;i++)HOST_CHECK(buf[i]==i+1);
    protect_calls=0;fail_at=0;HOST_CHECK(write_patch((u32)buf,a,6));HOST_CHECK(write_patch((u32)(buf+2),a,5));HOST_CHECK(rollback_patches());for(i=0;i<12;i++)HOST_CHECK(buf[i]==i+1);
    HOST_CHECK(!write_patch((u32)buf,a,33));HOST_CHECK(journal_count==0);
    HOST_CHECK(!write_patch((u32)buf,a,0));HOST_CHECK(journal_count==0);
    /* Failed restore must enter rollback with original protection saved. */
    protect_calls=0;fail_at=2;HOST_CHECK(!write_patch((u32)buf,a,6));HOST_CHECK(journal_count==1&&protection==0x40);HOST_CHECK(rollback_patches());HOST_CHECK(protection==0x20);for(i=0;i<12;i++)HOST_CHECK(buf[i]==i+1);
    /* Failed cache flush is a failed installation, even if bytes were written. */
    fail_at=0;flush_calls=0;fail_flush=1;HOST_CHECK(!write_patch((u32)buf,a,6));HOST_CHECK(journal_count==1);HOST_CHECK(rollback_patches());HOST_CHECK(protection==0x20);for(i=0;i<12;i++)HOST_CHECK(buf[i]==i+1);
    flush_calls=0;fail_flush=2;HOST_CHECK(write_patch((u32)buf,a,6));HOST_CHECK(!rollback_patches());HOST_CHECK(protection==0x20);for(i=0;i<12;i++)HOST_CHECK(buf[i]==i+1);
    puts("8 journal scenarios PASS (mocked protection, not Windows runtime)");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/'test.c').write_text(head+body+main);subprocess.run(['cc','-O2',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
