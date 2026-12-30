"""Exact-range immutable replay copies; mock actual COM Lock/Create/Unlock.
Optionally validate known vertex ranges from a previous v0.8.14 capture.
No driver execution; source unlock failure remains a hard diagnostic fault.
"""
from pathlib import Path
import subprocess,tempfile,sys,re,zipfile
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
typedef uint32_t u32;typedef uint8_t u8;typedef int32_t GHR;typedef void* HANDLE;
#define WIN
#define GM(o,i,t) ((t)(*(void***)(o))[i])
typedef GHR(*Gout)(void*,void*);typedef GHR(*G0)(void*);typedef u32(*Release)(void*);
static void ms_release(void**p){if(*p){GM(*p,2,Release)(*p);*p=0;}}
static int logs;static void g_msg(const char*s){logs++;}
'''
body=r'''
typedef struct {void **vt;RPDesc desc;u8 bytes[256];u32 locked,refs,id;} Obj;
static void *dv[28],*bv[14];static void **device=dv;static Obj vb,ib,copy[2];
static int fault,step,allocs,locks,unlocks;
static int fail(void){return ++step==fault;}
static u32 rel(void*p){Obj*o=p;HOST_CHECK(o->refs);return --o->refs;}
static GHR getdesc(void*p,void*out){*(RPDesc*)out=((Obj*)p)->desc;return 0;}
static GHR lock(void*p,u32 off,u32 bytes,void**out,u32 flags){Obj*o=p;HOST_CHECK(o->refs&&!o->locked&&off<=o->desc.size&&bytes<=o->desc.size-off&&bytes);HOST_CHECK(flags==(o->id<2?0x10u:0u));HOST_CHECK(!(flags==0x10&&(o->desc.usage&8)));locks++;if(fail())return -1;o->locked=1;*out=o->bytes+off;return 0;}
static GHR unlock(void*p){Obj*o=p;HOST_CHECK(o->locked);o->locked=0;unlocks++;return fail()?-1:0;}
static GHR create(u32 t,u32 bytes,u32 usage,u32 fmt,u32 pool,void**out,HANDLE*shared){HOST_CHECK(!pool&&!shared&&(usage==8||usage==24)&&bytes<=256&&bytes);allocs++;if(fail())return -1;Obj*o=&copy[t==6?0:1];HOST_CHECK(!o->refs);memset(o,0,sizeof *o);o->vt=bv;o->desc=(RPDesc){fmt,t,usage,0,bytes,0};o->refs=1;o->id=t==6?2:3;*out=o;return 0;}
static GHR cv(void*d,u32 b,u32 u,u32 f,u32 p,void**o,HANDLE*s){return create(6,b,u,f,p,o,s);}
static GHR ci(void*d,u32 b,u32 u,u32 f,u32 p,void**o,HANDLE*s){return create(7,b,u,f,p,o,s);}
static void init(u32 is){vb=(Obj){bv,{0,6,0x210,0,256,0},{0},0,1,0};ib=(Obj){bv,{is==2?101:102,7,0x200,0,256,0},{0},0,1,1};for(u32 j=0;j<256;j++)vb.bytes[j]=(u8)j;for(u32 j=0;j<6;j++)ib.bytes[(j+2)*is]=(u8)(5+j%3);rp_bytes=rp_buffer_fault=0;step=0;fault=0;}
static void clean(void){HOST_CHECK(vb.refs==1&&ib.refs==1&&!vb.locked&&!ib.locked&&!copy[0].refs&&!copy[1].refs);}
static void test_range(void){RPRange r;RPDesc v={0,6,0x200,0,256,0},i={101,7,0x200,0,256,0};
 HOST_CHECK(rp_range(&r,&v,&i,4,8,4,-3,5,3,2,2)&&r.vertex_offset==20&&r.vertex_bytes==24&&r.index_offset==4&&r.index_bytes==12);
 HOST_CHECK(rp_range(&r,&v,&i,4,8,5,2,5,3,2,4)&&r.vertex_offset==60&&r.index_bytes==12);
 i.format=102;HOST_CHECK(rp_range(&r,&v,&i,4,8,5,-3,5,3,2,4)&&r.index_offset==8&&r.index_bytes==24);
 HOST_CHECK(!rp_range(&r,&v,&i,4,8,4,-6,5,3,2,2));HOST_CHECK(!rp_range(&r,&v,&i,4,8,4,(-2147483647-1),5,3,2,2));HOST_CHECK(!rp_range(&r,&v,&i,4,8,4,1,0xffffffff,3,2,2));
 HOST_CHECK(!rp_range(&r,&v,&i,257,8,4,0,0,3,2,2));HOST_CHECK(!rp_range(&r,&v,&i,4,8,4,0,0,0xffffffff,2,2));HOST_CHECK(!rp_range(&r,&v,&i,4,0,4,0,0,3,2,2));HOST_CHECK(!rp_range(&r,&v,&i,4,8,4,0,0,3,0xffffffff,2));HOST_CHECK(!rp_range(&r,&v,&i,4,8,4,0,0,3,2,0xffffffff));HOST_CHECK(!rp_range(&r,&v,&i,4,8,5,0,0,3,2,0xffffffff));HOST_CHECK(!rp_range(&r,&v,&i,4,8,2,0,0,3,2,2));
 v.usage|=8;HOST_CHECK(!rp_range(&r,&v,&i,4,8,4,0,0,3,2,2));v.usage&=~8u;i.format=0;HOST_CHECK(!rp_range(&r,&v,&i,4,8,4,0,0,3,2,2));
 v.size=0xffffffff;i.size=256;i.format=101;HOST_CHECK(!rp_range(&r,&v,&i,0,32,4,0,0,RP_PACKET_MAX/32+1,0,1));
}
int main(void){dv[26]=cv;dv[27]=ci;bv[2]=rel;bv[11]=lock;bv[12]=unlock;bv[13]=getdesc;test_range();
 for(u32 is=2;is<=4;is+=2){void*a=0,*b=0;init(is);HOST_CHECK(rp_snapshot(&device,&vb,&ib,4,8,4,-3,5,3,2,2,&a,&b));HOST_CHECK(rp_bytes==24+6*is&&step==10);HOST_CHECK(((Obj*)a)->desc.usage==24&&((Obj*)b)->desc.usage==8);memset(vb.bytes,0,sizeof vb.bytes);memset(ib.bytes,0xff,sizeof ib.bytes);for(u32 j=0;j<24;j++)HOST_CHECK(((Obj*)a)->bytes[j]==20+j);for(u32 j=0;j<6;j++)HOST_CHECK(rp_index(((Obj*)b)->bytes+j*is,is)==j%3);ms_release(&a);ms_release(&b);clean();}
 for(int f=1;f<=10;f++){void*a=0,*b=0;init(2);fault=f;HOST_CHECK(!rp_snapshot(&device,&vb,&ib,4,8,4,-3,5,3,2,2,&a,&b)&&!a&&!b&&!rp_bytes);HOST_CHECK(rp_buffer_fault==(f==5||f==10));clean();}
 {void*a=0,*b=0;init(2);ib.bytes[4]=4;HOST_CHECK(!rp_snapshot(&device,&vb,&ib,4,8,4,-3,5,3,2,2,&a,&b)&&!a&&!b&&!rp_bytes);clean();init(2);ib.bytes[4]=8;HOST_CHECK(!rp_snapshot(&device,&vb,&ib,4,8,4,-3,5,3,2,2,&a,&b));clean();init(2);rp_bytes=RP_TOTAL_MAX-1;int before=allocs;HOST_CHECK(!rp_snapshot(&device,&vb,&ib,4,8,4,-3,5,3,2,2,&a,&b)&&allocs==before);clean();init(2);vb.desc.usage|=8;HOST_CHECK(!rp_snapshot(&device,&vb,&ib,4,8,4,-3,5,3,2,2,&a,&b)&&allocs==before);clean();}
 printf("16/32-bit exact immutable snapshots, 10 injected API faults, range/overflow/index/budget checks; %d allocations, %d lock attempts, %d unlocks PASS\n",allocs,locks,unlocks);return 0;}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d);c=p/'test.c';c.write_text(head+(root/'modules/graphics_packet_snapshot.inc').read_text()+body)
    subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined',str(c),'-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],check=True)
if '--capture' in sys.argv:
    with zipfile.ZipFile(sys.argv[sys.argv.index('--capture')+1]) as z:
        log=z.read('capture.log').decode(errors='replace')
    n=0;mesh=None
    for l in log.splitlines():
        if l.startswith('['):
            end=l.find('] ')
            if end>1:l=l[end+2:]
        if l.startswith('material_mesh '):mesh={k:int(v,0) for k,v in re.findall(r'(\w+)=(0x[0-9A-Fa-f]+|\d+)',l)}
        if l.startswith('packet buffer rejected expected_type=6'):
            assert mesh is not None
            size=int(re.search(r'size=(\d+)',l)[1]);base=mesh['base'];base-=2**32 if base>=2**31 else 0
            assert 0<=mesh['offset']+(base+mesh['min'])*mesh['stride']<=size
            assert mesh['offset']+(base+mesh['min']+mesh['verts'])*mesh['stride']<=size
            n+=1
    assert n;print(f'{n} previously rejected native vertex ranges within source descriptors; index contents/creation coverage still require runtime test')
