#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define WIN
#define __cdecl
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
typedef unsigned u32;typedef int GHR;typedef void* HANDLE;
#define GVT(o) (*(void***)(o))
#define GM(o,n,T) ((T)GVT(o)[n])
typedef GHR(*G0)(void*); typedef u32(*GU0)(void*);typedef GHR(*Gout)(void*,void*);typedef GHR(*Gset)(void*,u32,u32);typedef GHR(*Gget)(void*,u32,u32*);typedef GHR(*Gset2)(void*,u32,u32,u32);typedef GHR(*Gobj)(void*,u32,void**);typedef GHR(*Gbind)(void*,u32,void*);typedef GHR(*Gshader)(void*,const u32*,void**);typedef GHR(*Gdrawup)(void*,u32,u32,const void*,u32);typedef GHR(*Gtex_create)(void*,u32,u32,u32,u32,u32,u32,void**,HANDLE*);typedef GHR(*GMode)(void*,u32,void*);typedef GHR(*GAFormat)(void*,u32,u32,u32,u32,u32,u32);
typedef GHR(*GBCompile)(const void*,u32,const char*,const void*,void*,const char*,const char*,u32,u32,void**,void**);typedef void*(*GBPointer)(void*);typedef GHR(*GBConst)(void*,u32,const float*,u32);typedef GHR(*GBStateBlock)(void*,u32,void**);typedef GHR(*GBGetStream)(void*,u32,void**,u32*,u32*);typedef GHR(*GBSetStream)(void*,u32,void*,u32,u32);typedef GHR(*GBFVF)(void*,u32);typedef struct{float x,y,z,u,v;} GBVertex;
typedef struct{u32 format,type,usage,pool,ms,quality,w,h;}GDesc;typedef struct{u32 adapter,type;HANDLE window;u32 behavior;}GPDeviceCreation;
typedef struct O{void**vt;GDesc desc;unsigned refs;}O;
static void *ovt[20],*dvt[120],*fvt[20],*bvt[10];static O pool[256], dev={dvt,{0},1},factory={fvt,{0},1},blob={bvt,{0},1};static unsigned used;
static O* alloc(u32 w,u32 h,u32 f,u32 ms){assert(used<COUNT(pool));O*o=&pool[used++];*o=(O){ovt,{f,1,1,0,ms,0,w,h},1};return o;}
static unsigned rel(void*p){O*o=p;assert(o->refs);return --o->refs;}static void ref(void*p){if(p)((O*)p)->refs++;}static void ms_release(void**p){if(*p)rel(*p);*p=0;}
static int ms_desc(void*p,GDesc*x){if(!p)return 0;*x=((O*)p)->desc;return 1;}
static int level(void*p,u32 i,void**out){assert(i==0);*out=p;ref(p);return 0;}static int leveldesc(void*p,u32 i,GDesc*x){assert(!i);return !ms_desc(p,x);}
static int create_tex(void*d,u32 w,u32 h,u32 l,u32 u,u32 f,u32 po,void**out,HANDLE*sh){(void)d;(void)l;(void)u;(void)po;(void)sh;*out=alloc(w,h,f,0);return 0;}
static void *rt[4],*ds,*src,*depth,*ms_color[4],*ms_logical[4],*ms_depth,*tex[16],*shader;
static u32 vp[6]={0,0,1152,648,0,0x3f800000u},blend,mask=15,mrt_caps=4,fp16=1,copy_fail,draw_fail,draws,final_draws,copies,resolves,registrations,unregistrations,block_count,block_restore;
static u32 dxvk,resz_cap=1,resz_fail,resz_copies,pointsize=0x3f800000u;
static u32 ms_active,ms_request,ms_fault,ms_scene_lost,g_frames=1,render_generation=1,g_capture_active,g_capture_requested,g_recording,gb_enabled,gb_view,gb_fault,gb_frame;static int render_scene_open=1;
static struct{u32 active;}g_capture_modes;
#define MS_NATIVE_SURFACE(i) (src)
#define MS_NATIVE_TEXTURE(i) (src)
static int gp_active(void*d){return d==&dev;} static int mt_debug_active(void){return 0;}
static int getrt(void*d,u32 s,void**o){(void)d;*o=rt[s];ref(*o);return *o?0:-1;}
static int setrt(void*d,u32 s,void*o){(void)d;rt[s]=o;return 0;}
static int getds(void*d,void*o){(void)d;*(void**)o=ds;ref(ds);return ds?0:-1;}
static int setds(void*d,void*o){(void)d;ds=o;return 0;}
static int getvp(void*d,void*o){(void)d;memcpy(o,vp,sizeof(vp));return 0;}
static int setvp(void*d,void*o){(void)d;memcpy(vp,o,sizeof(vp));return 0;}
static int getcaps(void*d,void*o){(void)d;memset(o,0,128*4);((u32*)o)[60]=mrt_caps;return 0;}
static int getfactory(void*d,void*o){(void)d;*(void**)o=&factory;ref(&factory);return 0;}
static int getcreation(void*d,void*o){(void)d;*(GPDeviceCreation*)o=(GPDeviceCreation){0,1,0,0};return 0;}
static int getmode(void*f,u32 a,void*o){(void)f;(void)a;((u32*)o)[3]=21;return 0;}
static int checkfmt(void*f,u32 a,u32 t,u32 af,u32 us,u32 ty,u32 fmt){(void)f;(void)a;(void)t;(void)af;(void)us;(void)ty;return (fmt==113&&!fp16)||(fmt==0x5a534552u&&!resz_cap)?-1:0;}
static int qi(void*d,const void*i,void**o){(void)d;const u32*id=i;assert(id[0]==0x2eaa4b89u&&id[1]==0x4bdb0107u&&id[2]==0x540ff787u&&id[3]==0xe03c491cu);*o=dxvk?&factory:0;ref(*o);return dxvk?0:-1;}
static int rs(void*d,u32 k,u32 v){(void)d;if(k==27)blend=v;if(k==168)mask=v;if(k==154){if(v==0x7fa05000u){assert(dxvk&&resz_cap&&ds&&tex[0]&&((O*)tex[0])->desc.format==0x5a544e49u);resz_copies++;return resz_fail?-1:0;}pointsize=v;}return 0;}
static int getrs(void*d,u32 k,u32*v){(void)d;assert(k==154);*v=pointsize;return 0;}
static int gettex(void*d,u32 j,void**t){(void)d;*t=tex[j];ref(*t);return 0;}
static int ss(void*d,u32 j,u32 k,u32 v){(void)d;(void)j;(void)k;(void)v;return 0;}
static int bindtex(void*d,u32 j,void*t){(void)d;tex[j]=t;return 0;}
static int setshader(void*d,void*s){(void)d;shader=s;return 0;}
static int fvf(void*d,u32 f){(void)d;(void)f;return 0;}
static int constants(void*d,u32 i,const float*c,u32 n){(void)d;(void)i;(void)c;(void)n;return 0;}
static int draw(void*d,u32 prim,u32 count,const void*v,u32 stride){(void)d;(void)v;assert(prim==5&&count==2&&stride==20&&shader&&!ds);draws++;for(unsigned i=0;i<4;i++)for(unsigned j=0;j<4;j++)assert(!rt[i]||rt[i]!=tex[j]);if(draw_fail&&draws==draw_fail)return -1;if(rt[0]==src||rt[0]==ms_color[0]){assert(blend&&mask==7&&!rt[1]&&!rt[2]&&!rt[3]);final_draws++;}else assert(!blend&&mask==15);return 0;}
static int getstream(void*d,u32 i,void**b,u32*o,u32*s){(void)d;(void)i;*b=0;*o=*s=0;return 0;}
static int setstream(void*d,u32 i,void*b,u32 o,u32 s){(void)d;(void)i;(void)b;(void)o;(void)s;return 0;}
static int createblock(void*d,u32 t,void**b){(void)d;(void)t;*b=alloc(0,0,0,0);block_count++;return 0;}
static int ms_restore_block(void*b){assert(b);block_restore++;return 0;}
static int ms_restore_pair(void*d,void*r,void*z){(void)d;rt[0]=r;ds=z;return 0;}
static int ms_resolve(void*d,int i,int s){(void)d;assert(!i&&s);resolves++;return 1;}
static void* buffer(void*b){return b;}static int create_shader(void*d,const u32*c,void**out){(void)d;(void)c;*out=alloc(0,0,0,0);return 0;}
static unsigned reject_optional;
static int compile_mock(const void*s,u32 l,const char*n,const void*a,void*b,const char*e,const char*t,u32 f,u32 g,void**o,void**err){(void)s;(void)l;(void)n;(void)a;(void)b;(void)e;(void)t;(void)f;(void)g;*err=0;if(reject_optional&&(strstr(e,"Fold")||strstr(e,"Pair"))){*o=0;return -1;}*o=&blob;ref(&blob);return 0;}
static GBCompile gb_get_compiler(void){return compile_mock;}static void gp_compiler_diagnostic(void*o,const char*s){(void)o;(void)s;}
static char* put(char*p,const char*s){return stpcpy(p,s);}static u32 GetSystemDirectoryA(char*p,u32 n){(void)p;(void)n;return 0;}static void* GetModuleHandleA(const char*p){(void)p;return 0;}static void* LoadLibraryA(const char*p){(void)p;return 0;}static void* GetProcAddress(void*h,const char*p){(void)h;(void)p;return 0;}
static void g_msg(const char*s){(void)s;}
enum { GT_DOF, GT_DOF_PREPARE, GT_DOF_HALF_H, GT_DOF_HALF_V, GT_DOF_REDUCE,
       GT_DOF_QUARTER_H, GT_DOF_QUARTER_V, GT_DOF_COMPOSITE, GT_TEST_COUNT };
static u32 timed_begin,timed_end;
static void gt_begin(u32 n){assert(n<GT_TEST_COUNT);timed_begin|=1u<<n;}
static void gt_end(u32 n){assert(n<GT_TEST_COUNT);timed_end|=1u<<n;}
#include "graphics/modules/post_workspace.inc"
#include "graphics/modules/graphics_dof_live.inc"
static int reg(void*p){assert(p);registrations++;return 0;}static int unreg(void*p){assert(p);unregistrations++;return 0;}static int copy(void*d,void*s,const void*a,void*t,const void*b,u32 f){(void)d;(void)a;(void)b;(void)f;assert(s==ds&&((O*)t)->desc.format==DF_INTZ);copies++;return copy_fail?-1:0;}
static void begin(void){g_frames++;df_new_frame();pw_new_frame();df_mark_scene(&dev);draws=final_draws=timed_begin=timed_end=0;}
static void checkrestored(void){assert(rt[0]==(ms_active?ms_color[0]:src)&&ds==(ms_active?ms_depth:depth));assert(!rt[1]&&!rt[2]&&!rt[3]&&vp[2]==1152&&vp[3]==648);assert(registrations==unregistrations&&block_count==block_restore);}
int main(void){
 ovt[2]=rel;ovt[17]=leveldesc;ovt[18]=level;bvt[2]=rel;bvt[3]=buffer;fvt[2]=rel;fvt[8]=getmode;fvt[10]=checkfmt;
 dvt[0]=qi;dvt[58]=getrs;dvt[64]=gettex;dvt[6]=getfactory;dvt[7]=getcaps;dvt[9]=getcreation;dvt[23]=create_tex;dvt[37]=setrt;dvt[38]=getrt;dvt[39]=setds;dvt[40]=getds;dvt[47]=setvp;dvt[48]=getvp;dvt[57]=rs;dvt[59]=createblock;dvt[65]=bindtex;dvt[69]=ss;dvt[83]=draw;dvt[89]=fvf;dvt[91]=create_shader;dvt[92]=setshader;dvt[100]=setstream;dvt[101]=getstream;dvt[106]=create_shader;dvt[107]=setshader;dvt[109]=constants;
 src=alloc(1152,648,21,0);depth=alloc(1152,648,75,0);rt[0]=src;ds=depth;
 df_nv_checked=1;df_copy=copy;df_register=reg;df_unregister=unreg;
 begin();assert(!df_run(&dev)&&!copies&&!draws);df_mode=1;begin();assert(df_run(&dev)&&draws==2&&final_draws==1&&df_actual==1);assert(df_run(&dev)&&draws==2);checkrestored();
 df_mode=2;reject_optional=1;begin();assert(df_run(&dev)&&draws==7&&df_actual==2&&!df_folded_passes&&df_optional_failed);checkrestored();
 reject_optional=0;df_optional_failed=df_fold_count=0;begin();assert(df_run(&dev)&&draws==7&&df_actual==2&&df_folded_passes==4);checkrestored();{u32 n=pw_allocations;begin();assert(df_run(&dev)&&draws==7&&pw_allocations==n&&!pw_active);checkrestored();}df_mode=3;begin();assert(df_run(&dev)&&draws==7&&df_actual==3);assert(timed_begin==timed_end&&timed_end==255u);assert(df_folded_passes==4&&df_fold_fetches_saved>0);assert(!pw_live_kib&&pw_peak_live_kib>0&&pw_cached_kib>=pw_peak_live_kib);checkrestored();
 mrt_caps=2;begin();assert(df_run(&dev)&&draws==7&&df_actual==2);checkrestored();fp16=0;begin();assert(df_run(&dev)&&draws==2&&df_actual==1);checkrestored();fp16=1;mrt_caps=4;
 begin();df_depth_frame--;assert(!df_run(&dev)&&!draws);checkrestored();begin();copy_fail=1;assert(!df_run(&dev)&&!draws&&df_fault);checkrestored();copy_fail=df_fault=0;
 begin();draw_fail=2;assert(!df_run(&dev)&&!final_draws&&df_fault);checkrestored();draw_fail=df_fault=0;
 begin();draw_fail=7;assert(df_run(&dev)&&df_committed&&df_fault&&!df_actual&&!final_draws);assert(df_run(&dev)&&draws==7);checkrestored();draw_fail=df_fault=0;
 ms_active=1;ms_request=4;ms_color[0]=alloc(1152,648,21,4);ms_depth=alloc(1152,648,75,4);ms_logical[0]=src;rt[0]=ms_color[0];ds=ms_depth;begin();assert(df_run(&dev)&&resolves==1&&final_draws==1&&df_actual==3);checkrestored();
 /* DXVK uses the upstream interface and format capability, never NVAPI. */
 dxvk=1;u32 nc=copies,nr=registrations;
 for(u32 n=0;n<=8;n=n?2*n:2){
   ms_active=n!=0;ms_request=n;rt[0]=ms_active?ms_color[0]:src;ds=ms_active?ms_depth:depth;
   ((O*)ms_color[0])->desc.ms=((O*)ms_depth)->desc.ms=n;
   begin();assert(df_run(&dev)&&df_backend==DF_DEPTH_RESZ&&final_draws==1&&df_actual==3);checkrestored();
 }
 assert(resz_copies==4&&copies==nc&&registrations==nr&&pointsize==0x3f800000u);
 begin();resz_cap=0;assert(!df_run(&dev)&&df_fault&&!draws&&df_backend==DF_DEPTH_NONE&&copies==nc&&resz_copies==4);checkrestored();
 df_fault=0;resz_cap=1;begin();resz_fail=1;assert(!df_run(&dev)&&df_fault&&!draws&&resz_copies==5&&copies==nc);checkrestored();
 df_fault=resz_fail=0;begin();assert(df_run(&dev)&&resz_copies==6);checkrestored();
 df_free();pw_free();ms_release(&src);ms_release(&depth);ms_release(&ms_color[0]);ms_release(&ms_depth);for(unsigned i=0;i<used;i++)assert(!pool[i].refs);assert(factory.refs==1&&blob.refs==1);puts("PASS live DoF executor: off, classic, disk 1/2, MRT/FP16 fallback, stale depth, copy/draw failure, MSAA resolve, DXVK RESZ off/2/4/8, unsupported RESZ, failed command, no NVAPI on DXVK, no leaked mock refs");return 0;
}
