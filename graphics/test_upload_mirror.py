"""Real mirror upload bookkeeping and COM private-data ownership under ASan/UBSan.
Native GPU mappings are write-only in this mock; only CPU source data is observed."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parent
head=r'''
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
#include <string.h>
#include <stdlib.h>
typedef uint32_t u32;typedef uint8_t u8;typedef int32_t GHR;typedef void* HANDLE;
#define WIN
#define __cdecl
#define HOST_TEST 1
#define GM(o,i,t) ((t)(*(void***)(o))[i])
typedef GHR(*Gout)(void*,void*);typedef GHR(*G0)(void*);typedef u32(*Release)(void*);typedef Release GU0;typedef GHR(*Gcode)(void*,void*,u32*);
static void ms_release(void**p){if(*p){GM(*p,2,Release)(*p);*p=0;}}
static void g_msg(const char*s){}
static void*GetProcessHeap(void){return 0;}static void*HeapAlloc(void*h,u32 f,u32 n){return f==8?calloc(1,n):malloc(n);}static void HeapFree(void*h,u32 f,void*p){free(p);}
static void*render_device;static u32 render_ready=1,g_multithread;
'''
body=r'''
typedef struct O{void**vt;RPDesc desc;u8 bytes[256];u32 locked,refs;void*mirror;u32 info[2];u8 coverage[32];u32 coverage_size;}O;
static void *dv[89],*bv[14];static O device={dv,{0}, {0},0,1,0},vb,ib,mirrors[32];static u32 count,locks,unlocks,allocs,fail_alloc,fail_unlock,fail_free;
static u32 add(void*p){return ++((O*)p)->refs;}
static u32 release(void*p){O*o=p;HOST_CHECK(o->refs);if(!--o->refs&&o->mirror){ms_release(&o->mirror);}return o->refs;}
static GHR owner(void*p,void*out){*(void**)out=&device;add(&device);return 0;}
static GHR desc(void*p,void*out){*(RPDesc*)out=((O*)p)->desc;return 0;}
static GHR lock(void*p,u32 off,u32 size,void**out,u32 flags){O*o=p;HOST_CHECK(o->refs&&!o->locked&&off<=o->desc.size&&size<=o->desc.size-off);HOST_CHECK(!(flags&0x10));locks++;o->locked=1;*out=o->bytes+off;return 0;}
static GHR unlock(void*p){O*o=p;HOST_CHECK(o->locked);o->locked=0;unlocks++;return fail_unlock&&o==&vb?-1:0;}
static GHR privset(void*p,const void*g,const void*v,u32 n,u32 flags){O*o=p;if(!memcmp(g,gu_info_guid,16)){HOST_CHECK(!flags&&n==8);memcpy(o->info,v,n);return 0;}if(!memcmp(g,gu_bits_guid,16)){HOST_CHECK(!flags&&n<=32);memcpy(o->coverage,v,n);o->coverage_size=n;return 0;}HOST_CHECK(!memcmp(g,gu_guid,16)&&n==sizeof(void*)&&flags==1&&!o->mirror);o->mirror=(void*)v;GM(o->mirror,1,GU0)(o->mirror);return 0;}
static GHR privget(void*p,const void*g,void*out,u32*n){O*o=p;if(!memcmp(g,gu_info_guid,16)){HOST_CHECK(*n==8);if(!o->info[0])return -1;memcpy(out,o->info,8);return 0;}if(!memcmp(g,gu_bits_guid,16)){HOST_CHECK(*n==o->coverage_size);memcpy(out,o->coverage,*n);return 0;}HOST_CHECK(!memcmp(g,gu_guid,16)&&*n==sizeof(void*));if(!o->mirror)return -1;*(void**)out=o->mirror;GM(o->mirror,1,GU0)(o->mirror);return 0;}
static GHR privfree(void*p,const void*g){O*o=p;if(!o->mirror||fail_free)return -1;ms_release(&o->mirror);return 0;}
static GHR create(u32 t,u32 bytes,u32 usage,u32 fmt,u32 pool,void**out,HANDLE*shared){HOST_CHECK(pool==1&&!shared&&(usage==8||usage==24)&&bytes<=256&&bytes);allocs++;if(fail_alloc)return -1;O*o=&mirrors[count++];HOST_CHECK(count<32&&!o->refs);o->vt=bv;o->desc=(RPDesc){fmt,t,usage,pool,bytes,0};o->refs=1;*out=o;return 0;}
static GHR cv(void*d,u32 b,u32 u,u32 f,u32 p,void**o,HANDLE*s){return create(6,b,u,f,p,o,s);}
static GHR ci(void*d,u32 b,u32 u,u32 f,u32 p,void**o,HANDLE*s){return create(7,b,u,f,p,o,s);}
static void writepart(void*dest,u8*src,u32 size){gu_note(dest,src,size/4,size%4);memcpy(dest,src,size);}
int main(void){render_device=&device;dv[2]=release;dv[26]=cv;dv[27]=ci;bv[1]=add;bv[2]=release;bv[3]=owner;bv[4]=privset;bv[5]=privget;bv[6]=privfree;bv[11]=lock;bv[12]=unlock;bv[13]=desc;
 vb=(O){bv,{0,6,0x218,0,256,0},{0},0,1,0};ib=(O){bv,{101,7,0x208,0,256,0},{0},0,1,0};u8 source[256];for(u32 i=0;i<256;i++)source[i]=i;void*m=0,*m2=0,*map=0,*imap=0;RPDesc x;
 HOST_CHECK(gu_lock(&vb,0,0,&map,0x2000)==0&&gu_lock(&ib,0,256,&imap,0)==0);writepart((u8*)map+128,source+128,128);writepart(map,source,129);writepart(imap,source,256);HOST_CHECK(gu_scratch==576);
 HOST_CHECK(gu_unlock(&vb)==0&&gu_unlock(&ib)==0&&!gu_scratch&&!gu_mirrored&&!allocs&&gu_pending_bytes==576);HOST_CHECK(gu_mirror(&device,&vb,6,&m,&x)&&x.usage==0x218&&gu_mirror(&device,&ib,7,&m2,&x)&&gu_mirrored==2&&allocs==2&&!gu_pending_bytes);HOST_CHECK(!memcmp(((O*)m)->bytes,source,256)&&!memcmp(((O*)m2)->bytes,source,256));
 /* Retained version stays immutable after native changes and new upload. */
 HOST_CHECK(!gu_lock(&vb,0,0,&map,0x2000)&&!vb.mirror);memset(source,77,256);writepart(map,source,256);HOST_CHECK(!gu_unlock(&vb)&&gu_mirrored==2);ms_release(&m2);HOST_CHECK(gu_mirror(&device,&vb,6,&m2,&x)&&gu_mirrored==3);HOST_CHECK(((O*)m)->bytes[12]==12&&((O*)m2)->bytes[12]==77);ms_release(&m);ms_release(&m2);
 /* Partial full-lock uploads publish only proven bytes. A draw using a
    complete subrange is eligible; a missing index/vertex byte is not. */
 HOST_CHECK(!gu_lock(&ib,0,0,&imap,0));writepart((u8*)imap+32,source,64);HOST_CHECK(!gu_unlock(&ib)&&gu_mirror(&device,&ib,7,&m,&x)&&gu_partial==1);
 HOST_CHECK(gu_mirror_coverage(&device,m,&x,32,64,0,0)&&!gu_mirror_coverage(&device,m,&x,31,64,0,0));ms_release(&m);
 /* Partial lock ranges, invalid, nested GPU source and failed unlock never publish. */
 HOST_CHECK(!gu_lock(&vb,0,64,&map,0));writepart(map,source,64);HOST_CHECK(!gu_unlock(&vb)&&!gu_mirror(&device,&vb,6,&m,&x));
 HOST_CHECK(!gu_lock(&vb,0,0,&map,0));gu_note((u8*)map+250,source,4,0);HOST_CHECK(!gu_unlock(&vb)&&!vb.mirror);
 HOST_CHECK(!gu_lock(&vb,0,0,&map,0));gu_note(map,map,64,0);HOST_CHECK(!gu_unlock(&vb)&&!vb.mirror);
 fail_alloc=1;HOST_CHECK(!gu_lock(&vb,0,0,&map,0));writepart(map,source,256);HOST_CHECK(!gu_unlock(&vb)&&vb.mirror&&!gu_mirror(&device,&vb,6,&m,&x));fail_alloc=0;HOST_CHECK(!gu_mirror(&device,&vb,6,&m,&x));
 fail_unlock=1;HOST_CHECK(!gu_lock(&vb,0,0,&map,0));writepart(map,source,256);HOST_CHECK(gu_unlock(&vb)<0&&!vb.mirror);fail_unlock=0;
 /* Failed invalidation disables all live replay, without dropping the native ref. */
 HOST_CHECK(!gu_lock(&vb,0,0,&map,0));writepart(map,source,256);HOST_CHECK(!gu_unlock(&vb)&&vb.mirror);fail_free=1;HOST_CHECK(!gu_lock(&vb,0,0,&map,0)&&gu_fault);HOST_CHECK(!gu_mirror(&device,&vb,6,&m,&x)&&!gu_unlock(&vb));fail_free=0;gu_reset();HOST_CHECK(!gu_scratch&&gu_fault);gu_fault=0;HOST_CHECK(!privfree(&vb,gu_guid));
 HOST_CHECK(release(&vb)==0&&release(&ib)==0&&device.refs==1);for(u32 i=0;i<count;i++)HOST_CHECK(!mirrors[i].refs);HOST_CHECK(locks==unlocks&&!gu_pending_bytes);puts("CPU upload mirrors: concurrent buffers, split/overlap copies, version lifetime, partial/invalid/failed uploads, private refs and native flags PASS");return 0;}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);c=p/'test.c';c.write_text(head+(root/'modules/graphics_packet_snapshot.inc').read_text()+(root/'modules/graphics_upload_mirror.inc').read_text()+body)
 subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-I',str(root/'modules'),str(c),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
 subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined',str(root/'tests/upload_coverage_test.c'),'-o',str(p/'coverage')],check=True);subprocess.run([str(p/'coverage')],check=True)
 subprocess.run(['clang','-O2','-g','-fsanitize=address,undefined',str(root/'tests/upload_mark_test.c'),'-o',str(p/'mark')],check=True);subprocess.run([str(p/'mark')],check=True)

with tempfile.TemporaryDirectory() as d:
 p=Path(d);subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(root/'modules'),str(root/'tests/upload_ticket_test.c'),'-o',str(p/'ticket')],check=True);subprocess.run([str(p/'ticket')],check=True)
