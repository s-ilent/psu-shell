"""Run the actual scene MSAA manager against a strict simulated D3D9 device.
This is an ABI-independent control-flow/resource test, not a GPU test."""
from pathlib import Path
import tempfile, subprocess, os, shlex
root=Path(__file__).resolve().parent
src=r'''
#include <stdio.h>
#include <stdint.h>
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
#include <stdlib.h>
typedef unsigned u32;typedef long GHR;typedef void* HANDLE;
#define WIN
#define GVT(o) (*(void***)(o))
#define GM(o,n,T) ((T)GVT(o)[n])
typedef u32(*GU0)(void*);typedef GHR(*G0)(void*);typedef GHR(*Gout)(void*,void*);typedef GHR(*Gbind)(void*,u32,void*);typedef GHR(*Gobj)(void*,u32,void**);typedef GHR(*Gstretch)(void*,void*,const void*,void*,const void*,u32);typedef GHR(*Gsurface_create)(void*,u32,u32,u32,u32,u32,int,void**,HANDLE*);
typedef struct{u32 format,type,usage,pool,ms,quality,w,h;}GDesc;
static void *native[4];
#define MS_NATIVE_SURFACE(i) native[i]
static u32 g_multithread;
static char* put(char*p,const char*s){while(*s)*p++=*s++;return p;}
static char* g_hex(char*p,const char*s,u32 v){return p+sprintf(p,"%s%08x",s,v);}
static char* g_num(char*p,const char*s,u32 v){return p+sprintf(p,"%s%u",s,v);}
static unsigned restore_errors;
static void g_emit(char*b,char*p){*p=0;if(strstr(b,"restore at Present")||strstr(b,"restore after unmapped"))++restore_errors;puts(b);}
static void g_msg(const char*s){puts(s);}
static void *sv[20],*dv[119];
typedef struct S{void**vt;u32 refs;GDesc d;u32 content;}S;
static S pool[256];static int n,inside=1,fail_create,fail_resolve,fail_restart,fail_end_scene,fail_clear,fail_bind,fail_bind_second,bind_calls,clear_calls,clears,ends,begins,resolves;
static void *rt,*ds;static void **device=dv;
static S* make(u32 fmt,u32 ms,u32 w,u32 h){HOST_CHECK(n<256);S*s=&pool[n++];memset(s,0,sizeof(*s));s->vt=sv;s->refs=1;s->d.format=fmt;s->d.ms=ms;s->d.w=w;s->d.h=h;return s;}
static u32 add(void*p){return ++((S*)p)->refs;}
static u32 rel(void*p){HOST_CHECK(((S*)p)->refs);return --((S*)p)->refs;}
static GHR desc(void*p,void*out){*(GDesc*)out=((S*)p)->d;return 0;}
static void bind(void**slot,void*p){if(p)add(p);if(*slot)rel(*slot);*slot=p;}
static GHR binding_error(void){
    int first=fail_bind&&!--fail_bind;
    int second=fail_bind_second&&!--fail_bind_second;
    bind_calls++;
    return first?-77:second?-88:0;
}
static GHR setrt(void*d,u32 i,void*p){HOST_CHECK(!i&&p);GHR h=binding_error();if(h<0)return h;bind(&rt,p);return 0;}
static GHR setds(void*d,void*p){GHR h=binding_error();if(h<0)return h;bind(&ds,p);return 0;}
static GHR getrt(void*d,u32 i,void**p){HOST_CHECK(!i);*p=rt;add(rt);return 0;}
static GHR getds(void*d,void*p){*(void**)p=ds;if(ds)add(ds);return ds?0:-1;}
static GHR create(void*d,u32 w,u32 h,u32 fmt,u32 ms,u32 quality,int lock,void**out,HANDLE*share){HOST_CHECK(!quality&&!lock&&!share);if(fail_create)return -1;*out=make(fmt,ms,w,h);return 0;}
static GHR begin(void*d){HOST_CHECK(!inside);if(fail_restart){fail_restart--;return -33;}inside=1;begins++;return 0;}
static GHR end(void*d){HOST_CHECK(inside);if(fail_end_scene){fail_end_scene--;return -11;}inside=0;ends++;return 0;}
static GHR stretch(void*d,void*src,const void*a,void*dst,const void*b,u32 filter){S*s=src,*t=dst;HOST_CHECK(!inside&&!a&&!b&&!filter);HOST_CHECK(s->d.ms>1&&!t->d.ms&&s->d.format==t->d.format&&s->d.w==t->d.w&&s->d.h==t->d.h);resolves++;if(fail_resolve){fail_resolve--;return -22;}t->content=s->content;return 0;}
static GHR clear(void*d,u32 n,const void*r,u32 flags,u32 c,float z,u32 st){clear_calls++;HOST_CHECK(inside&&!n&&!r);HOST_CHECK(((S*)rt)->d.ms==((S*)ds)->d.ms);if(fail_clear&&(flags&6)){fail_clear=0;return -1;}if(((S*)rt)->d.ms)HOST_CHECK(flags==7&&z==1&&st==0);clears++;((S*)rt)->content=c;return 0;}
#include "modules/graphics_scene_msaa.inc"
int main(void){sv[1]=add;sv[2]=rel;sv[12]=desc;dv[28]=dv[29]=create;dv[34]=stretch;dv[37]=setrt;dv[38]=getrt;dv[39]=setds;dv[40]=getds;dv[41]=begin;dv[42]=end;dv[43]=clear;
S* back=make(22,0,3840,2160),*depth=make(75,0,3840,2160),*a=make(21,0,3840,2160),*b=make(21,0,3840,2160),*shadow=make(111,0,1024,1024),*shadowdepth=make(75,0,1024,1024);native[0]=a;native[2]=b;bind(&rt,back);bind(&ds,depth);ms_request=4;
HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active&&rt==ms_color[0]&&ds==ms_depth);HOST_CHECK(!ms_clear(&device,0,0,1,0x1234,1,0));((S*)rt)->content=100;
/* Native shadow pass saves the actual pair, not a single-sampled alias. */
void* saved_rt=rt,*saved_ds=ds;add(saved_rt);add(saved_ds);bind(&ds,shadowdepth);HOST_CHECK(!ms_switch(&device,0x5d09a2,0,shadow));HOST_CHECK(rt==shadow&&ds==shadowdepth);HOST_CHECK(!ms_switch(&device,0x5d0fc5,0,saved_rt));bind(&ds,saved_ds);rel(saved_rt);rel(saved_ds);HOST_CHECK(rt==ms_color[0]&&ds==ms_depth);
HOST_CHECK(!ms_switch(&device,0x49e218,0,b)&&rt==ms_color[2]&&a->content==100&&ds==ms_depth);((S*)rt)->content=200;
HOST_CHECK(!ms_switch(&device,0x49e2d1,0,ms_color[0])&&rt==ms_color[0]&&b->content==200);((S*)rt)->content=300;
ms_finish(&device);HOST_CHECK(!ms_active&&rt==a&&ds==depth&&a->content==300&&ms_frames==1&&inside&&begins==ends&&resolves==4);bind(&rt,back);
/* Reuse resources next frame, no repeated preflight resolve. */
int allocated=n;HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active&&n==allocated);HOST_CHECK(!ms_clear(&device,0,0,1,0,1,0));ms_finish(&device);HOST_CHECK(ms_frames==2&&n==allocated&&resolves==5);bind(&rt,back);
/* Initial clear failure restores both original attachments. */
HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active);fail_clear=1;HOST_CHECK(!ms_clear(&device,0,0,1,0,1,0));HOST_CHECK(!ms_active&&ms_fault&&rt==a&&ds==depth);bind(&rt,back);ms_free();
/* A failed restoration must not clear an unverified target/depth pair.
   Inject failure at each of the three binding calls, independently. */
for(int stage=1;stage<=3;stage++){
    ms_fault=0;HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active);
    int attempts=clear_calls;fail_clear=1;fail_bind=stage;
    HOST_CHECK(ms_clear(&device,0,0,1,0,1,0)==-77);
    HOST_CHECK(clear_calls==attempts+1&&!fail_bind&&!ms_active&&ms_fault);
    HOST_CHECK(!ms_back&&!ms_old_depth&&!ms_logical[0]&&!ms_logical[2]);
    /* The mock recovers device state explicitly before its next case.
       A failed native API call does not prove the real device recovered. */
    bind(&rt,back);bind(&ds,depth);ms_free();
}
/* Fail each initial pairing call. A successful rollback permits the native
   bind; a failed rollback must return its HRESULT without another bind. */
for(int initial=1;initial<=3;initial++){
    for(int rollback=0;rollback<=3;rollback++){
        ms_fault=0;fail_bind=initial;
        fail_bind_second=rollback?initial+rollback:0;
        int attempts=bind_calls;
        GHR h=ms_switch(&device,0x49b497,0,a);
        HOST_CHECK(h==(rollback?-88:0));
        HOST_CHECK(bind_calls-attempts==initial+(rollback?rollback:4));
        HOST_CHECK(!fail_bind&&!fail_bind_second&&!ms_active&&ms_fault);
        HOST_CHECK(!ms_back&&!ms_old_depth&&!ms_logical[0]&&!ms_logical[2]);
        if(!rollback)HOST_CHECK(rt==a&&ds==depth);
        bind(&rt,back);bind(&ds,depth);ms_free();
    }
}
/* Missing scene exit: report the actual failed restoration at Present. */
for(int stage=1;stage<=3;stage++){
    ms_fault=0;HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active);
    unsigned reports=restore_errors;inside=0;fail_bind=stage;
    ms_present(&device);
    HOST_CHECK(restore_errors==reports+1&&!fail_bind&&!ms_active&&ms_fault);
    HOST_CHECK(!ms_back&&!ms_old_depth&&!ms_logical[0]&&!ms_logical[2]);
    bind(&rt,back);bind(&ds,depth);inside=1;ms_free();
}
/* A new incompatible native slot arrives after successful allocation. */
for(int stage=1;stage<=3;stage++){
    ms_fault=0;HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active);
    native[1]=shadow;
    unsigned reports=restore_errors;fail_bind=stage;
    HOST_CHECK(ms_switch(&device,0x49e218,0,shadow)==-77);
    HOST_CHECK(restore_errors==reports+1&&!fail_bind&&!ms_active&&ms_fault);
    HOST_CHECK(!ms_back&&!ms_old_depth&&!ms_logical[0]&&!ms_logical[2]);
    native[1]=0;bind(&rt,back);bind(&ds,depth);ms_free();
}
/* Unsupported allocation must not change the original rendering path. */
ms_fault=0;fail_create=1;HOST_CHECK(!ms_switch(&device,0x49b497,0,a));HOST_CHECK(!ms_active&&rt==a&&ds==depth&&ms_fault);bind(&rt,back);ms_free();
/* Resolve failure during preflight must restore BeginScene and stay native. */
ms_fault=0;fail_create=0;fail_resolve=2;HOST_CHECK(!ms_switch(&device,0x49b497,0,a));HOST_CHECK(!ms_active&&rt==a&&ds==depth&&ms_fault&&inside&&begins==ends);bind(&rt,back);ms_free();
/* Resolve failure does not falsely report a successful target switch.
   Native post-processing can ignore HRESULT; bind its intended destination. */
for(int kind=0;kind<5;kind++){
    ms_fault=ms_scene_lost=0;ms_last_error=0;
    HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active);
    HOST_CHECK(!ms_clear(&device,0,0,1,0,1,0));((S*)rt)->content=777;
    unsigned before=ms_resolves;
    fail_resolve=kind==0?1:kind==1?2:0;fail_restart=kind==2?1:kind==3?2:0;fail_end_scene=kind==4?1:0;
    GHR h=ms_switch(&device,0x49e218,0,b);
    HOST_CHECK(rt==ms_color[2]&&ds==ms_depth);
    HOST_CHECK(h==(kind==1?-22:kind==3?-33:kind==4?-11:0));
    HOST_CHECK(ms_resolves-before==(kind==0||kind==2));
    HOST_CHECK(ms_fault==(kind==1||kind==3||kind==4));
    HOST_CHECK(ms_scene_lost==(kind==3)&&inside==(kind!=3));
    if(kind==3){unsigned old=resolves;HOST_CHECK(ms_switch(&device,0x49e2d1,0,ms_color[0])==-33&&resolves==old&&!inside);}
    else {HOST_CHECK(!ms_switch(&device,0x49e2d1,0,ms_color[0]));}
    ms_finish(&device);HOST_CHECK(!ms_active&&rt==a&&ds==depth);
    /* A subsequent verified native BeginScene is the recovery boundary. */
    if(!inside){inside=1;begins++;}
    HOST_CHECK(begins==ends);ms_scene_lost=0;ms_last_error=0;
    bind(&rt,back);ms_free();
}
/* Original attachments still have only their owner + current device binding. */
HOST_CHECK(a->refs==1&&b->refs==1&&shadow->refs==1&&shadowdepth->refs==1&&back->refs==2&&depth->refs==2);for(int i=6;i<n;i++)HOST_CHECK(!pool[i].refs);puts("scene MSAA mock: paired allocation, shadow transition, resolve ordering, reuse, clear/allocation/resolve failures, failed clear/initial-bind recovery, missing-exit/unmapped restore diagnostics, state/ref restoration PASS");}
'''
for fmt in (21,36):
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);(p/'t.c').write_text(src.replace('make(21,0,3840,2160)',f'make({fmt},0,3840,2160)'));subprocess.run([os.environ.get('CC','cc'),'-std=c99','-O2',*shlex.split(os.environ.get('CFLAGS','')),'-I',str(root),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)

with tempfile.TemporaryDirectory() as d:
 p=Path(d);subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(root/'modules'),str(root/'tests/msaa_resolve_transaction_test.c'),'-o',str(p/'resolve')],check=True);subprocess.run([str(p/'resolve')],check=True)
