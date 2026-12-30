"""Host test of actual ATOC policy, scope, restoration and failure paths."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parent
src=r'''
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdio.h>
#include <string.h>
typedef unsigned u32;typedef long GHR;
#define WIN
#define GVT(o) (*(void***)(o))
#define GM(o,n,T) ((T)GVT(o)[n])
typedef GHR(*Gget)(void*,u32,u32*);typedef GHR(*Gset)(void*,u32,u32);typedef GHR(*Gobj)(void*,u32,void**);typedef GHR(*Gout)(void*,void*);typedef u32(*GU0)(void*);
typedef struct{u32 format,type,usage,pool,ms,quality,w,h;}GDesc;
static void *dv[119],*tv[20],*sv[20];static void **device=dv,**texture=tv,**scene=sv;
static u32 ms_active=1,ms_fault,g_multithread,g_recording,rs[210],fvf=0x142,usage,refs,fail_state=999,fail_value,slot=0;
static int ms_slot(void*p){return slot;}
static void ms_release(void**p){if(*p){HOST_CHECK(refs);refs--;*p=0;}}
static void g_msg(const char*s){puts(s);}
static unsigned state_reads,rt_calls,tex_calls;
static GHR get(void*d,u32 i,u32*v){state_reads++;*v=rs[i];return 0;}
static GHR set(void*d,u32 i,u32 v){if(i==fail_state&&v==fail_value)return -1;rs[i]=v;return 0;}
static GHR rt(void*d,u32 i,void**p){rt_calls++;*p=&scene;refs++;return 0;}
static GHR tex(void*d,u32 i,void**p){tex_calls++;*p=&texture;refs++;return 0;}
static GHR getfvf(void*d,void*p){*(u32*)p=fvf;return 0;}
static u32 type(void*p){return 3;}
static GHR desc(void*p,u32 i,GDesc*d){memset(d,0,sizeof(*d));d->usage=usage;return 0;}
#include "modules/graphics_a2c.inc"
int main(void){GAChange c;u32 orig[210];dv[38]=rt;dv[64]=tex;dv[90]=getfvf;dv[57]=set;dv[58]=get;tv[10]=type;tv[17]=desc;
rs[7]=rs[14]=rs[15]=rs[161]=1;rs[25]=5;rs[24]=192;rs[27]=1;rs[19]=5;rs[20]=6;rs[171]=1;rs[162]=0xffffffff;rs[181]=0;ga_supported=1;ga_mode=1;
memcpy(orig,rs,sizeof(rs));HOST_CHECK(!ga_begin(&device,&c));ga_ssaa_supported=1;
rs[15]=0;state_reads=rt_calls=tex_calls=0;HOST_CHECK(!ga_begin(&device,&c)&&state_reads==1&&!rt_calls&&!tex_calls&&!refs);rs[15]=1;
rs[27]=0;state_reads=0;HOST_CHECK(ga_begin(&device,&c)&&state_reads==10);ga_end(&device,&c);ga_draws=0;rs[27]=1;
HOST_CHECK(ga_begin(&device,&c)&&!refs&&rs[181]==SSAA_TOKEN&&rs[27]==1&&rs[24]==192&&rs[15]==1);rs[181]=0;HOST_CHECK(!memcmp(orig,rs,sizeof(rs)));rs[181]=SSAA_TOKEN;ga_end(&device,&c);HOST_CHECK(!memcmp(orig,rs,sizeof(rs))&&ga_draws==1&&ga_converted==0);
rs[19]=2;rs[20]=1;memcpy(orig,rs,sizeof(rs));HOST_CHECK(ga_begin(&device,&c)&&rs[27]&&rs[181]==SSAA_TOKEN);ga_end(&device,&c);HOST_CHECK(!memcmp(orig,rs,sizeof(rs))&&ga_draws==2&&ga_converted==0);
slot=1;HOST_CHECK(!ga_begin(&device,&c)&&!refs);slot=0;fvf=0x144;HOST_CHECK(!ga_begin(&device,&c));fvf=0x142;usage=1;HOST_CHECK(!ga_begin(&device,&c)&&!refs);usage=0;ga_paused=1;HOST_CHECK(!ga_begin(&device,&c));ga_paused=0;ms_active=0;HOST_CHECK(!ga_begin(&device,&c));ms_active=1;
rs[19]=5;rs[20]=6;rs[24]=32;HOST_CHECK(!ga_begin(&device,&c));rs[24]=192;rs[206]=1;HOST_CHECK(!ga_begin(&device,&c));rs[206]=0;rs[162]=1;HOST_CHECK(!ga_begin(&device,&c));rs[162]=0xffffffff;rs[171]=3;HOST_CHECK(!ga_begin(&device,&c));rs[171]=1;rs[14]=0;HOST_CHECK(!ga_begin(&device,&c));rs[14]=1;
rs[181]=A2C_TOKEN;HOST_CHECK(!ga_begin(&device,&c)&&rs[181]==A2C_TOKEN);rs[181]=0;
memcpy(orig,rs,sizeof(rs));fail_state=181;fail_value=SSAA_TOKEN;HOST_CHECK(!ga_begin(&device,&c)&&ga_fault&&!memcmp(orig,rs,sizeof(rs)));ga_fault=0;fail_state=999;HOST_CHECK(ga_begin(&device,&c));fail_state=181;fail_value=0;ga_end(&device,&c);HOST_CHECK(ga_fault&&rs[27]==1&&!refs);
puts("Cutout SSAA actual host module: native alpha/blend preserved, eligibility, pause, ownership, failures PASS");}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text(src);subprocess.run(['cc','-std=c99','-O2','-I',str(root),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
