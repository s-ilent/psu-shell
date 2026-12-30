"""Strict mock of the live bloom pass executor: no feedback, correct blend,
source/target dimensions, pass order, and restoration on failed draws."""
from pathlib import Path
import tempfile,subprocess,json
root=Path(__file__).resolve().parent
# Check embedded compiler source exactly matches editable HLSL.
lines=(root/'modules/bloom_source.inc').read_text().splitlines()[2:]
assert ''.join(json.loads(x.rstrip(';')) for x in lines)==(root/'shaders/post/bloom.hlsl').read_text()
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
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define GVT(o) (*(void***)(o))
#define GM(o,n,T) ((T)GVT(o)[n])
typedef u32(*GU0)(void*);typedef GHR(*G0)(void*);typedef GHR(*Gout)(void*,void*);typedef GHR(*Gbind)(void*,u32,void*);typedef GHR(*Gobj)(void*,u32,void**);typedef GHR(*Gstretch)(void*,void*,const void*,void*,const void*,u32);typedef GHR(*Gsurface_create)(void*,u32,u32,u32,u32,u32,int,void**,HANDLE*);typedef GHR(*Gtex_create)(void*,u32,u32,u32,u32,u32,u32,void**,HANDLE*);typedef GHR(*Gshader)(void*,const u32*,void**);typedef GHR(*Gset)(void*,u32,u32);typedef GHR(*Gset2)(void*,u32,u32,u32);typedef GHR(*Gdrawup)(void*,u32,u32,const void*,u32);
typedef struct{u32 format,type,usage,pool,ms,quality,w,h;}GDesc;
static u32 g_multithread,g_recording,g_frames=1;
static void* native[4],*native_tex[4];
#define MS_NATIVE_SURFACE(i) native[i]
#define MS_NATIVE_TEXTURE(i) native_tex[i]
static char* put(char*p,const char*s){while(*s)*p++=*s++;return p;}
static char* g_hex(char*p,const char*s,u32 v){return p+sprintf(p,"%s%08x",s,v);}
static char* g_num(char*p,const char*s,u32 v){return p+sprintf(p,"%s%u",s,v);}
static void g_emit(char*b,char*p){*p=0;puts(b);}
static void g_msg(const char*s){puts(s);}
static u32 GetSystemDirectoryA(char*p,u32 n){return 0;}
static HANDLE LoadLibraryA(const char*p){return 0;}
static void* GetProcAddress(HANDLE h,const char*p){return 0;}
static void *ov[20],*dv[119],*bv[6];
typedef struct O{void**vt;u32 refs;GDesc d;struct O*surface;u32 type,content;}O;
static u32 test_format=21;
static int test_blend=0,test_linear=0,fail_fp16_alloc=0,fail_fp16_while_grade=0;
static O pool[256];static int n,draws,fail_draw,created,inside=1,resolve_count;
static void **device=dv;
static void *rt,*ds;static u32 vp[6];
typedef struct {void* tex[16],*vb,*vs,*ps;u32 rs[210],ss[4][16],fvf,offset,stride;float constants[12];}State;
static State live,saved;
static O* make(void**vt,u32 type,u32 w,u32 h){HOST_CHECK(n<256);O*s=&pool[n++];memset(s,0,sizeof(*s));s->vt=vt;s->refs=1;s->type=type;s->d.format=test_format;s->d.w=w;s->d.h=h;return s;}
static u32 add(void*p){return ++((O*)p)->refs;}
static u32 rel(void*p){O*o=p;HOST_CHECK(o->refs);if(--o->refs==0&&o->surface)rel(o->surface);return o->refs;}
static GHR desc(void*p,void*out){*(GDesc*)out=((O*)p)->d;return 0;}
static u32 type(void*p){return ((O*)p)->type;}
static GHR surface(void*p,u32 i,void**out){HOST_CHECK(!i&&((O*)p)->surface);*out=((O*)p)->surface;add(*out);return 0;}
static GHR begin(void*d){HOST_CHECK(!inside);inside=1;return 0;}
static GHR end(void*d){HOST_CHECK(inside);inside=0;return 0;}
static GHR stretch(void*d,void*src,const void*r,void*dst,const void*s,u32 f){HOST_CHECK(!inside&&!r&&!s&&!f&&((O*)src)->d.ms==4&&!((O*)dst)->d.ms);((O*)dst)->content=((O*)src)->content;resolve_count++;return 0;}
static void *fv[20];
static O factory={fv,1,{0},0,0,0};
static GHR getfactory(void*d,void**p){*p=&factory;add(*p);return 0;}
static GHR getcreation(void*d,void*p){struct {u32 adapter,type;HANDLE window;u32 behavior;} c={0};memcpy(p,&c,sizeof(c));return 0;}
static GHR getmode(void*d,u32 i,void*p){u32 *v=p;v[0]=3840;v[1]=2160;v[2]=60;v[3]=21;return 0;}
static GHR checkformat(void*d,u32 a,u32 t,u32 m,u32 u,u32 type,u32 f){
 if(u==(1u|0x20000u)&&f==113&&type==3)return test_linear?0:-1;
 HOST_CHECK(u==(1u|0x80000u)&&type==3&&(f==test_format||f==113));return test_blend?0:-1;}
static O back={ov,1,{35,1,0,0,0,0,3840,2160},0,1,0};
static GHR getback(void*d,u32 swap,u32 idx,u32 type,void**p){HOST_CHECK(!swap&&!idx&&!type);*p=&back;add(*p);return 0;}
static GHR getrt(void*d,u32 i,void**p){if(i){*p=0;return -1;}*p=rt;add(rt);return 0;}
static GHR getds(void*d,void*p){*(void**)p=ds;if(ds)add(ds);return ds?0:-1;}
static GHR setrt(void*d,u32 i,void*p){HOST_CHECK(!i&&p);for(int j=0;j<16;j++)HOST_CHECK(!live.tex[j]||((O*)live.tex[j])->surface!=p);rt=p;vp[0]=vp[1]=0;vp[2]=((O*)p)->d.w;vp[3]=((O*)p)->d.h;return 0;}
static GHR setds(void*d,void*p){ds=p;return 0;}
static GHR setvp(void*d,void*p){memcpy(vp,p,sizeof(vp));return 0;}
static GHR getvp(void*d,void*p){memcpy(p,vp,sizeof(vp));return 0;}
static GHR getstream(void*d,u32 i,void**p,u32*off,u32*stride){HOST_CHECK(!i);*p=live.vb;if(*p)add(*p);*off=live.offset;*stride=live.stride;return 0;}
static GHR setstream(void*d,u32 i,void*p,u32 off,u32 stride){HOST_CHECK(!i);live.vb=p;live.offset=off;live.stride=stride;return 0;}
static GHR setrs(void*d,u32 i,u32 x){live.rs[i]=x;return 0;}
static GHR setss(void*d,u32 i,u32 j,u32 x){live.ss[i][j]=x;return 0;}
static GHR settex(void*d,u32 i,void*p){HOST_CHECK(!p||((O*)p)->surface!=rt);live.tex[i]=p;return 0;}
static GHR setvs(void*d,void*p){live.vs=p;return 0;}
static GHR setps(void*d,void*p){live.ps=p;return 0;}
static GHR setfvf(void*d,u32 f){live.fvf=f;return 0;}
static GHR setconstant(void*d,u32 i,const float*c,u32 n){HOST_CHECK(!i&&n==3);memcpy(live.constants,c,48);return 0;}
static int grade_pressure(void);
static GHR createtex(void*d,u32 w,u32 h,u32 levels,u32 usage,u32 fmt,u32 p,void**out,HANDLE*shared){HOST_CHECK(levels==1&&usage==1&&(fmt==test_format||fmt==113)&&!p&&!shared);if(fmt==113&&(fail_fp16_alloc||grade_pressure())){*out=0;return -1;}O*t=make(ov,3,w,h);t->surface=make(ov,1,w,h);t->d.format=t->surface->d.format=fmt;*out=t;created++;return 0;}
static GHR capture(void*b);
static GHR createblock(void*d,u32 i,void**out){HOST_CHECK(i==1);*out=make(bv,0,0,0);return capture(*out);}
static GHR capture(void*b){saved=live;return 0;}
static GHR apply(void*b){live=saved;return 0;}
#include "modules/graphics_scene_msaa.inc"
#include "modules/post_workspace.inc"
#include "modules/graphics_bloom_live.inc"
static int grade_pressure(void){return fail_fp16_while_grade&&(pw_active&(1u<<PW_GRADE));}
static GHR draw(void*d,u32 type,u32 count,const void*verts,u32 stride){const GBVertex*q=verts;HOST_CHECK(type==5&&count==2&&stride==sizeof(GBVertex)&&!ds&&live.vs==gb_shader[4]&&live.fvf==0x102);HOST_CHECK(vp[2]==((O*)rt)->d.w&&vp[3]==((O*)rt)->d.h);HOST_CHECK(q[0].x<-1&&q[0].y>1&&q[3].u==1&&q[3].v==1);HOST_CHECK(!live.rs[7]&&!live.rs[14]&&!live.rs[15]&&!live.rs[194]);HOST_CHECK(((live.ps==gb_shader[GB_RAW_GLOW]||live.ps==gb_shader[GB_LUT_BAKE])&&!live.tex[0])||(live.tex[0]&&((O*)live.tex[0])->surface!=rt));for(unsigned i=1;i<4;++i)if(live.tex[i])HOST_CHECK(((O*)live.tex[i])->surface!=rt);draws++;if(draws==fail_draw)return -1;
#if PSU_BLOOM_OPTICAL
if(gb_optical_state==1 && (live.ps==gb_shader[BO_EXTRACT]||
    (gb_shader[GB_LINEAR_OPTICAL]&&live.ps==gb_shader[GB_LINEAR_OPTICAL]))) {
 HOST_CHECK(live.tex[1]==(gb_glow_valid?gb_glow_tex:native_tex[0]));
 HOST_CHECK(live.constants[11]==(gb_glow_valid?gb_glow_gain*.01f:0.f));
 if(gb_glow_valid)HOST_CHECK(pw_active&(1u<<PW_GLARE));
}
if(gb_optical_state==1&&live.ps==gb_shader[BO_MIX]){
 HOST_CHECK(live.constants[3]==gb_coarse*.01f&&live.constants[7]==gb_spread*.01f);
}
#endif
if(live.ps==gb_shader[GB_LUT_BAKE]&&gb_shader[GB_LUT_BAKE]) {
 HOST_CHECK(rt==gc_lut_surf&&!live.tex[0]&&!live.tex[1]&&!live.tex[2]&&vp[2]==1089&&vp[3]==33&&!live.rs[27]);
} else if(live.ps==gb_shader[GB_LUT_GRADE]&&gb_shader[GB_LUT_GRADE]) {
 HOST_CHECK(live.tex[0]==native_tex[0]&&!live.tex[1]&&live.tex[2]==gc_lut_tex&&gc_lut_state==2&&!live.rs[27]);
 HOST_CHECK(rt==gc_surf);
} else if(live.ps==gb_shader[GB_LUT_COMPOSITE]&&gb_shader[GB_LUT_COMPOSITE]) {
 HOST_CHECK(live.tex[0]==native_tex[0]&&live.tex[1]&&live.tex[2]==gc_lut_tex&&gc_lut_state==2&&!live.rs[27]);
 HOST_CHECK(rt==gc_surf);
#if PSU_BLOOM_OPTICAL
 if(gb_glow_valid&&gb_glow_bypass_frame==g_frames)HOST_CHECK(live.tex[3]==gb_glow_tex&&live.constants[11]==gb_glow_gain*.01f);
#endif
} else if(live.ps==gb_shader[GB_GLOW_ADD]&&gb_shader[GB_GLOW_ADD]) {
#if PSU_BLOOM_OPTICAL
 HOST_CHECK(rt==native[0]&&live.tex[0]==gb_glow_tex&&live.rs[27]&&live.rs[168]==7&&gb_glow_bypass_frame==g_frames);
 HOST_CHECK(live.constants[11]==gb_glow_gain*.01f);
#endif
 ((O*)rt)->content++;
} else if(live.ps==gb_shader[GB_RAW_GLOW]&&gb_shader[GB_RAW_GLOW]) {
 HOST_CHECK(!live.rs[27]&&live.rs[168]==7&&!live.tex[1]);
 HOST_CHECK((live.constants[11]>0)==(live.tex[0]!=0));
 ((O*)rt)->content++;
} else if(live.ps==gb_shader[GB_LINEAR_EXTRACT]&&gb_shader[GB_LINEAR_EXTRACT]) {
 HOST_CHECK(live.tex[0]==native_tex[0]&&((O*)rt)->d.format==113&&!live.rs[27]&&live.constants[3]==gc_gamma*.01f);
} else if(live.ps==gb_shader[GB_LINEAR_COMPOSITE]&&gb_shader[GB_LINEAR_COMPOSITE]) {
 HOST_CHECK(live.tex[0]==native_tex[0]&&live.tex[1]&&((O*)live.tex[1])->d.format==113&&!live.rs[27]);
 HOST_CHECK(live.constants[8]==gc_gamma*.01f&&live.constants[9]==gc_sat*.01f&&live.constants[10]==gb_strength*.01f);
 if(ms_active){HOST_CHECK(rt==ms_color[0]&&live.rs[168]==7);((O*)rt)->content++;}
 else HOST_CHECK(rt==gc_surf&&live.rs[168]==15);
} else if(live.ps==gb_shader[5]||live.ps==gb_shader[6]||(gb_shader[GB_GT7]&&live.ps==gb_shader[GB_GT7])){HOST_CHECK(!live.rs[27]);if(live.ps==gb_shader[5]||live.ps==gb_shader[GB_GT7]){HOST_CHECK(live.constants[8]==(float)gc_gamma*.01f&&live.constants[9]==(float)gc_sat*.01f);HOST_CHECK(live.tex[0]==native_tex[0]);}if(rt==native[0]||(ms_active&&rt==ms_color[0])){HOST_CHECK(live.rs[168]==7);((O*)rt)->content++;}else HOST_CHECK(rt==gc_surf&&live.rs[168]==15);}
else if(rt==native[0]||(ms_active&&rt==ms_color[0])){HOST_CHECK(live.ps==gb_shader[3]&&live.rs[27]==(gb_view!=2)&&live.rs[19]==2&&live.rs[20]==2&&live.rs[168]==7);HOST_CHECK(live.constants[10]==(gb_view==2?4.0f:(float)gb_strength*.01f));((O*)rt)->content++;}else if(live.ps==gb_shader[7]){HOST_CHECK(test_blend&&live.rs[27]&&live.rs[19]==5&&live.rs[20]==6&&live.rs[168]==7&&!live.tex[1]);HOST_CHECK(((O*)live.tex[0])->d.w==(((O*)rt)->d.w+1)/2);}else HOST_CHECK(!live.rs[27]&&live.rs[168]==15);
live.vb=0;live.offset=live.stride=0;return 0;}
int main(void){fv[2]=rel;fv[10]=checkformat;dv[6]=getfactory;dv[8]=getmode;dv[9]=getcreation;ov[1]=add;ov[2]=rel;ov[10]=type;ov[12]=desc;ov[18]=surface;bv[2]=rel;bv[4]=capture;bv[5]=apply;dv[18]=getback;dv[23]=createtex;dv[34]=stretch;dv[41]=begin;dv[42]=end;dv[37]=setrt;dv[38]=getrt;dv[39]=setds;dv[40]=getds;dv[47]=setvp;dv[48]=getvp;dv[57]=setrs;dv[59]=createblock;dv[65]=settex;dv[69]=setss;dv[83]=draw;dv[89]=setfvf;dv[92]=setvs;dv[100]=setstream;dv[101]=getstream;dv[107]=setps;dv[109]=setconstant;
O*a=make(ov,1,3840,2160),*t=make(ov,3,3840,2160),*depth=make(ov,1,3840,2160),*vb=make(ov,1,0,0),*u=make(ov,3,64,64);u->surface=make(ov,1,64,64);t->surface=a;add(a);native[0]=a;native_tex[0]=t;rt=a;ds=depth;live.vb=vb;live.tex[0]=u;live.offset=8;live.stride=36;live.rs[7]=live.rs[14]=live.rs[15]=1;live.fvf=0x142;vp[2]=3840;vp[3]=2160;vp[5]=0x3f800000;State original=live;u32 originalvp[6];memcpy(originalvp,vp,sizeof(vp));
gb_dev=&device;for(int i=0;i<5;i++)gb_shader[i]=make(ov,0,0,0);gb_shader[7]=make(ov,0,0,0);gb_enabled=1;gb_strength=35;gb_threshold=70;gb_knee=20;gb_peak=25;HOST_CHECK(gb_auto_levels(720)==4&&gb_auto_levels(1080)==5&&gb_auto_levels(2160)==6);
#ifdef PSU_TEST_LUT_MOCK
 test_linear=1;gc_enabled=1;gb_levels=3;
 for(int i=5;i<=6;i++)gb_shader[i]=make(ov,0,0,0);
 for(int i=GB_LINEAR_EXTRACT;i<=GB_LUT_COMPOSITE;i++)gb_shader[i]=make(ov,0,0,0);
#ifdef PSU_TEST_LUT_FAIL
 fail_draw=1;
#endif
 gc_run(&device);
 HOST_CHECK(gc_runs==1&&draws==3&&!gc_fault&&a->content==1&&!pw_active&&!memcmp(&live,&original,sizeof(live)));
#ifdef PSU_TEST_LUT_FAIL
 HOST_CHECK(gc_lut_state==3&&!gc_lut_used);
#else
 HOST_CHECK(gc_lut_state==2&&gc_lut_used);
#endif
 fail_draw=0;g_frames++;gc_gamma=200;gc_sat=80;int prev=created;gc_run(&device);
 HOST_CHECK(draws==5&&gc_runs==2&&created==prev);
 g_frames++;gb_run(&device);
 HOST_CHECK(gb_runs==1&&gc_runs==3&&gb_linear_completed&&draws==12&&!memcmp(&live,&original,sizeof(live)));
#ifdef PSU_TEST_LUT_FAIL
 HOST_CHECK(gc_lut_state==3&&!gc_lut_used);
#else
 HOST_CHECK(gc_lut_state==2&&gc_lut_used);
#endif
 HOST_CHECK(!pw_active&&rt==a&&ds==depth);
 gb_free();pw_free();
 HOST_CHECK(!gc_lut_state&&!gc_lut_tex&&!gc_lut_surf&&!pw_cached_kib);
 for(int i=6;i<n;i++)HOST_CHECK(!pool[i].refs);
 puts("GT7 LUT mock: one-time bake, combined/standalone mapping, failed bake fallback, state restore and cleanup PASS");return 0;
#endif
#ifdef PSU_TEST_LINEAR_MOCK
 test_linear=1;gc_enabled=1;gb_levels=3;
 gb_shader[5]=make(ov,0,0,0);gb_shader[6]=make(ov,0,0,0);
 gb_shader[GB_LINEAR_EXTRACT]=make(ov,0,0,0);gb_shader[GB_LINEAR_COMPOSITE]=make(ov,0,0,0);
 gb_shader[GB_GT7]=make(ov,0,0,0);
 /* Unsupported allocation before any draw: fall back without changing grade. */
 fail_fp16_alloc=1;gb_run(&device);
 HOST_CHECK(gb_runs==1&&draws==6&&a->content==1&&!gc_runs&&!gb_fault&&!pw_active);
 gc_run(&device);HOST_CHECK(gc_runs==1&&gc_map_actual==1&&a->content==2&&draws==8);
 fail_fp16_alloc=0;g_frames++;gb_linear_attempted=gb_linear_completed=0;
 int before=draws;gb_run(&device);
 HOST_CHECK(gb_runs==2&&gc_runs==2&&gb_linear_completed&&gc_map_actual==2&&draws==before+7&&a->content==3&&!pw_active);
 gc_run(&device);HOST_CHECK(draws==before+7&&gc_runs==2);
 HOST_CHECK(rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&!memcmp(vp,originalvp,sizeof(vp)));
 /* Intermediate failure may still allow an independent grade. */
 g_frames++;gb_linear_completed=0;before=draws;fail_draw=draws+2;
 gb_run(&device);HOST_CHECK(gb_fault&&!gb_linear_completed&&gc_frame!=g_frames&&a->content==3);
 fail_draw=0;gc_run(&device);HOST_CHECK(gc_runs==3&&a->content==4);
 /* A failed final native write must never be retried with another grade. */
 g_frames++;gb_fault=0;before=draws;fail_draw=draws+7;gb_run(&device);
 HOST_CHECK(gb_fault&&gc_frame==g_frames&&a->content==4&&!pw_active);
 gc_run(&device);HOST_CHECK(draws==before+7&&gc_runs==3);
 fail_draw=0;gb_fault=0;g_frames++;gb_linear_completed=0;
 O*m=make(ov,1,3840,2160),*md=make(ov,1,3840,2160);m->d.ms=md->d.ms=4;
 m->content=20;ms_active=1;ms_request=4;ms_color[0]=m;ms_logical[0]=a;add(a);rt=m;ds=md;
 before=draws;gb_run(&device);HOST_CHECK(gb_linear_completed&&gc_runs==4&&gb_runs==3&&draws==before+6&&m->content==21&&a->content==20&&resolve_count==1);
 HOST_CHECK(rt==m&&ds==md&&inside&&!memcmp(&live,&original,sizeof(live)));
 ms_free();rel(md);rt=a;ds=depth;gb_free();pw_free();
 HOST_CHECK(!pw_active&&!pw_cached_kib&&a->refs==2&&depth->refs==1&&vb->refs==1);
 for(int i=6;i<n;i++)HOST_CHECK(!pool[i].refs);
 puts("linear optical mock: allocation fallback, combined mapping, no feedback, final write failure, MSAA, ref cleanup PASS");
 return 0;
#endif
#ifdef PSU_TEST_OPTICAL_REJECT
 gb_run(&device);HOST_CHECK(!gb_runs&&!draws&&!pw_active);gb_free();pw_free();return 0;
#endif
#ifdef PSU_TEST_OPTICAL_MOCK
 /* Product must not depend on the retired extraction/reconstruction shaders. */
 for(int i=0;i<3;++i)ms_release(&gb_shader[i]);
 /* Seed compiled shader objects; real D3DCompile is tested separately. */
 for(int i=BO_EXTRACT;i<=BO_SNAPSHOT;i++)gb_shader[i]=make(ov,0,0,0);
 gb_optical_state=1;
 O*gt=make(ov,3,960,540);gt->surface=make(ov,1,960,540);
 native[2]=gt->surface;native_tex[2]=gt;
 rt=native[2];gb_glow_begin(&device);HOST_CHECK(gb_glow_armed&&gb_glow_depart(&device));
 rt=a;gb_capture_glow(&device);
 HOST_CHECK(gb_glow_valid&&draws==1&&pw_active==(1u<<PW_GLARE));
 HOST_CHECK(pw_live_kib==16200u&&gb_glow_w==1920&&gb_glow_h==1080);
 gb_shader[GB_GLOW_ADD]=make(ov,0,0,0);gb_glow_bypass_frame=g_frames;
 gb_preview_request=(1u<<DB_BLOOM)|(1u<<DB_GLARE);gb_coarse=65;gb_spread=125;
 gb_run(&device);
 HOST_CHECK(gb_runs==1&&draws==24&&gb_glow_uses==1&&gb_glow_direct_uses==1&&a->content==2&&!gb_fault);
 HOST_CHECK(pw_active==((1u<<PW_GLARE)|(1u<<PW_BLOOM))&&gb_preview_frame==g_frames);
 HOST_CHECK(gb_tex[gb_preview_result]&&gb_tex[gb_preview_shape]&&gb_tex[gb_preview_result]!=gb_tex[gb_preview_shape]);
 gb_preview_release();gb_preview_request=0;HOST_CHECK(pw_active==(1u<<PW_GLARE)&&!gb_preview_mask);
 HOST_CHECK(rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&!memcmp(vp,originalvp,sizeof(vp)));
 gb_shader[GB_RAW_GLOW]=make(ov,0,0,0);
 gb_view=3;gb_frame=~0u;int prior=draws;gb_run(&device);
 HOST_CHECK(gb_raw_status==1&&draws==prior+1&&a->content==3&&pw_active==(1u<<PW_GLARE));
 gb_glow_release(1);HOST_CHECK(!pw_active&&!pw_live_kib&&!gb_glow_tex);
 g_frames++;gb_run(&device);HOST_CHECK(gb_raw_status==2&&draws==prior+2&&a->content==4&&!pw_active);
 /* Integrated optical + LUT: the direct glow is composed inside the final
    mapper, not by a second native write after the LUT. */
 gb_view=0;g_frames++;gc_enabled=1;test_linear=1;gb_levels=3;
 for(int i=5;i<=6;++i)gb_shader[i]=make(ov,0,0,0);
 for(int i=GB_LINEAR_EXTRACT;i<=GB_LUT_COMPOSITE;++i)if(!gb_shader[i])gb_shader[i]=make(ov,0,0,0);
 rt=native[2];gb_glow_begin(&device);HOST_CHECK(gb_glow_depart(&device));rt=a;gb_capture_glow(&device);
 gb_glow_bypass_frame=g_frames;prior=draws;gb_run(&device);
 HOST_CHECK(gb_linear_completed&&gc_lut_used&&gc_runs==1&&gb_glow_direct_uses==2&&a->content==5&&draws==prior+16);
 HOST_CHECK(pw_active==(1u<<PW_GLARE)&&!memcmp(&live,&original,sizeof(live)));
 gb_glow_release(1);
 /* Reject the first optical allocation only while the full-size grade lease
    is held. Retire the cache to force new physical allocations. */
 pw_free();g_frames++;gb_levels=3;fail_fp16_while_grade=1;prior=draws;
 gb_run(&device);
 HOST_CHECK(gb_runs==5&&draws==prior+14&&gc_frame!=g_frames&&!gb_fault&&!pw_active);
 fail_fp16_while_grade=0;gc_run(&device);HOST_CHECK(gc_runs==2&&draws==prior+16&&!pw_active);
 rel(gt);native[2]=native_tex[2]=0;
 gb_free();pw_free();HOST_CHECK(!pw_cached_kib);
 for(int i=6;i<n;i++)HOST_CHECK(!pool[i].refs);
 puts("optical live mock: authored snapshot lease, 22 passes, no feedback, same-frame consumption and restore PASS");
 return 0;
#endif
gb_run(&device);HOST_CHECK(gb_runs==1&&draws==12&&created==(test_blend?6:11)&&a->content==1&&!gb_fault&&rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&!memcmp(vp,originalvp,sizeof(vp)));gb_run(&device);HOST_CHECK(draws==12);g_frames++;gb_run(&device);HOST_CHECK(draws==24&&created==(test_blend?6:11)&&gb_runs==2&&a->content==2);
/* Cross-effect reuse without new allocation; concurrent leases cannot alias. */
{void *x=0,*xs=0,*y=0,*ys=0;int c=created;
 HOST_CHECK(pw_begin(&device,PW_DOF)&&pw_acquire(&device,PW_DOF,1920,1080,test_format,&x,&xs));
 HOST_CHECK(created==c&&pw_reuses>0&&!pw_begin(&device,PW_DOF));
 HOST_CHECK(pw_begin(&device,PW_GLARE)&&pw_acquire(&device,PW_GLARE,960,540,test_format,&y,&ys));
 HOST_CHECK(x!=y&&xs!=ys&&created==c);
 pw_end(PW_GLARE,1);pw_end(PW_DOF,1);}
 /* A failed intermediate draw does not composite and restores game state. */
g_frames++;fail_draw=draws+2;gb_run(&device);HOST_CHECK(gb_fault&&gb_runs==2&&a->content==2&&rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&!memcmp(vp,originalvp,sizeof(vp)));/* Combined path: resolve source A, add into live multisample colour,
   restore its paired depth, leave A dirty for the next native resolve. */
{O*m=make(ov,1,3840,2160),*md=make(ov,1,3840,2160);m->d.ms=md->d.ms=4;m->content=20;ms_active=1;ms_request=4;ms_color[0]=m;ms_logical[0]=a;add(a);rt=m;ds=md;gb_fault=0;fail_draw=0;g_frames++;gb_run(&device);HOST_CHECK(resolve_count==1&&gb_runs==3&&m->content==21&&a->content==20&&rt==m&&ds==md&&inside&&!memcmp(&live,&original,sizeof(live)));ms_free();rel(md);rt=a;ds=depth;}
/* Comparison modes use no passes when off and a non-additive RGB-only final pass when isolated. */
HOST_CHECK(gb_next_view(0)==1&&gb_next_view(1)==2&&gb_next_view(2)==3&&gb_next_view(3)==0);gb_view=1;g_frames++;int before_compare=draws;gb_run(&device);HOST_CHECK(draws==before_compare&&gb_runs==3);gb_view=2;g_frames++;gb_run(&device);HOST_CHECK(draws==before_compare+12&&gb_runs==4&&!gb_fault&&a->content==21&&!memcmp(&live,&original,sizeof(live)));gb_view=0;
/* Grade is independent of actual presentation precision. */
HOST_CHECK(gb_format==test_format&&gb_wanted_format==test_format);for(int i=0;i<PW_SLOTS;i++)if(pw_slots[i].surf)HOST_CHECK(((O*)pw_slots[i].surf)->d.format==test_format&&!pw_slots[i].owner);
gc_enabled=1;back.d.format=22;gb_linear_failed=15; /* force legacy map for existing state mock */
/* SDR grading: independent toggle, non-MSAA scratch then RGB copy,
   no feedback; MSAA resolve then one RGB-only pass; failure restoration. */
for(int i=5;i<7;i++)gb_shader[i]=make(ov,0,0,0);gc_enabled=1;gc_gamma=235;gc_sat=100;g_frames++;before_compare=draws;int prevcreated=created;gc_run(&device);HOST_CHECK(gc_runs==1&&draws==before_compare+2&&created==prevcreated+1&&rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live)));gc_run(&device);HOST_CHECK(draws==before_compare+2);g_frames++;gc_run(&device);HOST_CHECK(gc_runs==2&&created==prevcreated+1);
gc_enabled=0;g_frames++;before_compare=draws;gc_run(&device);HOST_CHECK(draws==before_compare);gc_enabled=1;gb_view=2;g_frames++;gc_run(&device);HOST_CHECK(draws==before_compare);gb_view=0;
O*m2=make(ov,1,3840,2160),*md2=make(ov,1,3840,2160);m2->d.ms=md2->d.ms=4;m2->content=40;ms_active=1;ms_request=4;ms_color[0]=m2;ms_logical[0]=a;add(a);rt=m2;ds=md2;g_frames++;before_compare=draws;int oldresolve=resolve_count;gc_run(&device);HOST_CHECK(gc_runs==3&&draws==before_compare+1&&resolve_count==oldresolve+1&&m2->content==41&&a->content==40&&rt==m2&&ds==md2&&inside&&!memcmp(&live,&original,sizeof(live)));ms_free();rel(md2);rt=a;ds=depth;
g_frames++;fail_draw=draws+1;gc_run(&device);HOST_CHECK(gc_fault&&gc_runs==3&&rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live)));fail_draw=0;
{void *x=0,*xs=0;HOST_CHECK(pw_begin(&device,PW_DOF)&&pw_acquire(&device,PW_DOF,1920,1080,test_format,&x,&xs));pw_end(PW_DOF,0);HOST_CHECK(pw_poisoned&&!pw_begin(&device,PW_GLARE));u32 live_kib=pw_live_kib;pw_end(PW_DOF,1);HOST_CHECK(pw_live_kib==live_kib&&pw_poisoned);}
gb_free();pw_free();HOST_CHECK(!pw_poisoned&&!pw_device&&!pw_active&&!pw_live_kib&&!pw_cached_kib&&a->refs==2&&depth->refs==1&&vb->refs==1);for(int i=6;i<n;i++)HOST_CHECK(!pool[i].refs);puts("live bloom + SDR grade mock: pass order, no feedback, RGB-only write, MSAA resolve, toggle, cache reuse, failure and state restoration PASS");}
'''
for fmt in (21,36):
 for blend in (0,1):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);(p/'t.c').write_text(src.replace('test_format=21;',f'test_format={fmt};').replace('test_blend=0;',f'test_blend={blend};'));subprocess.run(['cc','-std=c99','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(root),str(p/'t.c'),'-DPSU_BLOOM_TEST_LEGACY=1','-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
# Product build: verify capability rejection preserves the native scene, then
# execute the actual authored capture and optical path with compiled mocks.
for extra in (['-DPSU_TEST_OPTICAL_REJECT=1'], ['-DPSU_TEST_OPTICAL_MOCK=1']):
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);(p/'t.c').write_text(src)
  subprocess.run(['cc','-std=c99','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-DPSU_BLOOM_TEST_LEGACY=0',*extra,'-I',str(root),str(p/'t.c'),'-o',str(p/'t')],check=True)
  subprocess.run([str(p/'t')],check=True)

# Combined FP16 route with the real executor; preseeded shaders are not SM3 compilation.
for fmt in (21,36):
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);(p/'t.c').write_text(src.replace('test_format=21;',f'test_format={fmt};'))
  subprocess.run(['cc','-std=c99','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-DPSU_TEST_LINEAR_MOCK=1','-DPSU_BLOOM_TEST_LEGACY=1','-I',str(root),str(p/'t.c'),'-o',str(p/'t')],check=True)
  subprocess.run([str(p/'t')],check=True)

# LUT bake and analytic fallback exercise the same state/ownership executor.
for fail in (0,1):
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);(p/'t.c').write_text(src)
  extra=['-DPSU_TEST_LUT_FAIL=1'] if fail else []
  subprocess.run(['cc','-std=c99','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-DPSU_TEST_LUT_MOCK=1','-DPSU_BLOOM_TEST_LEGACY=1',*extra,'-I',str(root),str(p/'t.c'),'-o',str(p/'t')],check=True)
  subprocess.run([str(p/'t')],check=True)
