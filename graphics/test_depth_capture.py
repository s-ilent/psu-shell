"""Host replay of the actual capture-only FP16 side-attachment executor."""
from pathlib import Path
import os,shlex,subprocess,tempfile
r=Path(__file__).resolve().parent
source=(r/'modules/graphics_depth_capture.inc').read_text().split('static void dn_save')[0]
head=r'''
#include <stdint.h>
#include <stdio.h>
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
typedef uint32_t u32;typedef long GHR;
#define WIN
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define GM(o,n,T) ((T)(*(void***)(o))[n])
typedef GHR(*Gget)(void*,u32,u32*);typedef GHR(*Gout)(void*,void*);typedef GHR(*Gobj)(void*,u32,void**);typedef GHR(*Gset)(void*,u32,u32);typedef GHR(*GBConst)(void*,u32,float*,u32);typedef GHR(*Gdrawidx)(void*,u32,int,u32,u32,u32,u32);typedef GHR(*Gclear)(void*,u32,const void*,u32,u32,float,u32);
typedef GHR(*Gtex_create)(void*,u32,u32,u32,u32,u32,u32,void**,void*);typedef GHR(*Gsurface_create)(void*,u32,u32,u32,u32,u32,int,void**,void*);
typedef struct {u32 format,type,usage,pool,ms,quality,w,h;} GDesc;
static struct {u32 active;} g_capture_modes={1};static int gp_geometry_active(void){return 1;}
static u32 pl_debug=2,pl_fault,g_frames=10;
static int refs,draws,clears,fail_draw,fail_alloc,fail_set,set_calls;
static int token_rt,token_ds,token_side,token_depth;static void *original=&token_rt,*depth=&token_ds,*side=&token_side,*sdepth=&token_depth,*rt=&token_rt,*ds=&token_ds,*tex;
static u32 rs[256],vp[6]={0,0,3840,2160,0,0x3f800000},origvp[6];static float ps[4]={1,0,0,2};
static char *put(char*p,const char*s){while(*s)*p++=*s++;return p;}static void g_emit(char*b,char*p){*p=0;puts(b);}
static void ms_release(void**p){if(*p){refs--;*p=0;}}
static int ms_desc(void*s,GDesc*d){HOST_CHECK(s==original);*d=(GDesc){21,1,1,0,8,0,3840,2160};return 1;}
static GHR ms_pair(void*d,void*r,void*z){rt=r;ds=z;memset(vp,0,sizeof(vp));return 0;}
#define ms_restore_pair ms_pair
static GHR get(void*d,u32 k,u32*p){*p=rs[k];return 0;}
static GHR set(void*d,u32 k,u32 v){set_calls++;if(fail_set&&rt==side){fail_set=0;return -1;}rs[k]=v;return 0;}
static GHR getrt(void*d,u32 slot,void**o){if(slot){*o=0;return -1;}*o=rt;refs++;return 0;}
static GHR getds(void*d,void*o){*(void**)o=ds;refs++;return 0;}
static float scale=2;static GHR gettransform(void*d,u32 k,u32*p){float m[16]={scale,0,0,0,0,3,0,0,0,0,-1,-1,0,0,-1,0};HOST_CHECK(k==3);memcpy(p,m,64);return 0;}
static GHR getvp(void*d,void*o){memcpy(o,vp,sizeof(vp));return 0;}static GHR setvp(void*d,void*o){memcpy(vp,o,sizeof(vp));return 0;}
static GHR getpc(void*d,u32 r,float*p,u32 n){HOST_CHECK(r==8&&n==1);memcpy(p,ps,16);return 0;}static GHR setpc(void*d,u32 r,float*p,u32 n){HOST_CHECK(r==8&&n==1);memcpy(ps,p,16);return 0;}
static GHR create_tex(void*d,u32 w,u32 h,u32 l,u32 usage,u32 fmt,u32 pool,void**o,void*x){HOST_CHECK(w==3840&&h==2160&&l==1&&usage==1&&fmt==113);if(fail_alloc)return -1;*o=tex;refs++;return 0;}
static GHR get_surface(void*d,u32 l,void**o){HOST_CHECK(l==0);*o=side;refs++;return 0;}
static GHR create_depth(void*d,u32 w,u32 h,u32 fmt,u32 ms,u32 quality,int discard,void**o,void*x){HOST_CHECK(fmt==75&&ms==0);*o=sdepth;refs++;return 0;}
static GHR clear(void*d,u32 n,const void*r,u32 f,u32 c,float z,u32 s){HOST_CHECK(rt==side&&ds==sdepth&&f==3&&z==1&&c==0);clears++;return 0;}
static GHR draw(void*d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count){HOST_CHECK(rt==side&&ds==sdepth&&rs[27]==0&&rs[52]==0&&rs[168]==15&&rs[194]==0&&rs[161]==0&&rs[206]==0&&rs[28]==0&&ps[3]==3);HOST_CHECK(type==5&&base==4&&min==2&&verts==30&&start==7&&count==11);draws++;return fail_draw?-1:0;}
'''
main=r'''
static void check(void){HOST_CHECK(rt==original&&ds==depth&&rs[27]==1&&rs[52]==1&&rs[168]==7&&rs[194]==1&&rs[161]==1&&rs[206]==1&&rs[28]==1&&ps[3]==2&&!memcmp(vp,origvp,sizeof(vp)));}
int main(void){void* vt[119]={0},*tv[20]={0};void**d=vt,**t=tv;tex=&t;tv[18]=get_surface;
 vt[45]=gettransform;vt[58]=get;vt[57]=set;vt[38]=getrt;vt[40]=getds;vt[48]=getvp;vt[47]=setvp;vt[110]=getpc;vt[109]=setpc;vt[23]=create_tex;vt[29]=create_depth;vt[43]=clear;vt[82]=draw;
 rs[14]=1;rs[23]=4;rs[27]=rs[52]=rs[194]=rs[161]=rs[206]=rs[28]=1;rs[168]=7;memcpy(origvp,vp,sizeof(vp));
 dn_replay(&d,5,4,2,30,7,11);check();HOST_CHECK(refs==3&&draws==1&&clears==1&&dn_draws==1&&dn_projection_valid==1);
 dn_replay(&d,5,4,2,30,7,11);check();HOST_CHECK(refs==3&&draws==2&&clears==1&&dn_draws==2);
 rs[27]=rs[52]=rs[194]=rs[161]=rs[206]=rs[28]=0;rs[168]=15;set_calls=0;
 dn_replay(&d,5,4,2,30,7,11);HOST_CHECK(!set_calls&&draws==3&&dn_draws==3&&refs==3);
 rs[27]=rs[52]=rs[194]=rs[161]=rs[206]=rs[28]=1;rs[168]=7;
 dn_closed=1;dn_replay(&d,5,4,2,30,7,11);check();HOST_CHECK(draws==3&&dn_draws==3);dn_closed=0;
 scale=3;dn_projection_record(&d,vp);HOST_CHECK(dn_projection_valid==2);scale=2;g_frames++;dn_replay(&d,5,4,2,30,7,11);check();HOST_CHECK(clears==2&&dn_draws==1&&dn_projection_valid==1);
 rs[14]=0;dn_replay(&d,5,4,2,30,7,11);HOST_CHECK(dn_skips==1&&draws==4);rs[14]=1;
 fail_draw=1;dn_replay(&d,5,4,2,30,7,11);check();HOST_CHECK(dn_fault&&refs==3&&!pl_fault&&dn_draws==1);dn_free();HOST_CHECK(!refs);
 dn_fault=0;fail_draw=0;fail_set=1;dn_replay(&d,5,4,2,30,7,11);check();HOST_CHECK(dn_fault&&refs==3&&!pl_fault);dn_free();HOST_CHECK(!refs);
 dn_fault=0;fail_alloc=1;dn_replay(&d,5,4,2,30,7,11);check();HOST_CHECK(dn_fault&&!refs&&!pl_fault);
 return 0;}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'t.c').write_text(head+source+main);subprocess.run([os.environ.get('CC','cc'),'-O2',*shlex.split(os.environ.get('CFLAGS','')),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
print('Depth/normal capture: FP16 allocation, one clear/frame, replay args, depth-write gate, restoration and injected failures PASS')
