"""Host-execute the live scoped per-pixel binding and restoration with a fake SDK device."""
from pathlib import Path
import tempfile, subprocess
r=Path(__file__).resolve().parent
src=r'''
#include <stdint.h>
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
#include <math.h>
typedef uint32_t u32;typedef long GHR;
#define WIN
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define GM(o,n,T) ((T)(*(void***)(o))[n])
#define GVT(o) (*(void***)(o))
typedef GHR(*Gout)(void*,void*);typedef GHR(*Gget)(void*,u32,u32*);typedef GHR(*Gget2)(void*,u32,u32,u32*);typedef GHR(*Gset)(void*,u32,u32);typedef GHR(*Gobj)(void*,u32,void**);typedef GHR(*Gcode)(void*,void*,u32*);typedef u32(*GU0)(void*);typedef GHR(*Gshader)(void*,const u32*,void**);typedef GHR(*GBConst)(void*,u32,const float*,u32);typedef void*(*GBPointer)(void*);typedef GHR(*GBCompile)(const void*,u32,const char*,const void*,void*,const char*,const char*,u32,u32,void**,void**);
typedef struct {u32 format,type,usage,pool,ms,quality,w,h;} GDesc;
static u32 g_recording,g_multithread,ms_active=1;
static void *rt,*texture,*decl,*current_vs,*current_ps;static u32 fvf,rs[256],ts[4][33],lighttype=3;static float vc[136],pc[240],oldvc[136],oldpc[240];static int refs,fail_bind;static unsigned fog_queries;
static char* put(char*p,const char*s){while(*s)*p++=*s++;return p;}static char*g_hex(char*p,const char*s,u32 v){return p+sprintf(p,"%s%08x",s,v);}static void g_emit(char*b,char*p){*p=0;puts(b);}static void g_msg(const char*s){puts(s);}
static void ms_release(void**p){if(*p){/* shader stubs are not ref-counted in this test */if(*p==rt||*p==texture||*p==decl)refs--;*p=0;}}
static int ms_slot(void*p){return p==rt?0:-1;}static int ms_native_slot(void*p){return ms_slot(p);}static GBCompile gb_get_compiler(void){return 0;}
#include "modules/graphics_perpixel.inc"
static GHR get(void*d,u32 k,u32*p){if(k==35||k==140||k==48||k==34||k==36||k==37||k==38)fog_queries++;*p=rs[k];return 0;}static GHR set(void*d,u32 k,u32 v){rs[k]=v;return 0;}
static GHR getts(void*d,u32 s,u32 k,u32*p){*p=ts[s][k];return 0;}
static GHR get_fvf(void*d,u32*p){*p=fvf;return 0;}static GHR getvs(void*d,void**p){*p=current_vs;return 0;}static GHR getps(void*d,void**p){*p=current_ps;return 0;}
static GHR setvs(void*d,void*p){current_vs=p;return 0;}static GHR setps(void*d,void*p){if(p&&fail_bind){fail_bind=0;return -1;}current_ps=p;return 0;}
static GHR getrt(void*d,u32 s,void**p){*p=rt;refs++;return 0;}static GHR gettex(void*d,u32 s,void**p){*p=texture;refs++;return 0;}static GHR getdecl(void*d,void**p){*p=decl;refs++;return 0;}
static GHR getdecldata(void*d,void*p,u32*n){static const u32 a[]={0,2,0x000c0000,0x00030002,0x00180000,0x00050001,0xff,0x11};static const u32 b[]={0,2,0x000c0000,0x00010002,0x00180000,0x00030002,0x00240000,0x00050001,0xff,0x11};static const u32 c[]={0,2,0x000c0000,0x00030002,0x00180000,0x00050001,0x00200000,0x01050001,0xff,0x11};static const u32 e[]={0,2,0x000c0000,0x00010002,0x00180000,0x00030002,0x00240000,0x00050001,0x002c0000,0x01050001,0xff,0x11};int weighted=(fvf&0xe)==0xa,two=(fvf&0xf00)==0x200;*n=4+weighted+two;if(p)memcpy(p,two?(weighted?e:c):(weighted?b:a),*n*8);return 0;}
static u32 tex_type(void*d){return 3;}static GHR tex_desc(void*d,u32 s,GDesc*p){memset(p,0,sizeof(*p));return 0;}
static GHR mat(void*d,float*p){for(int i=0;i<17;i++)p[i]=i+0.5f;return 0;}
static GHR getlightenable(void*d,u32 i,u32*p){*p=i==0;return 0;}static GHR getlight(void*d,u32 i,u32*p){float f[26]={0};f[1]=1;f[5]=2;f[9]=3;f[16]=1;f[19]=100;f[21]=1;memcpy(p,f,sizeof(f));p[0]=lighttype;return 0;}
static GHR matrix(void*d,u32 i,u32*p){float m[16]={0};m[0]=m[5]=m[10]=m[15]=1;if(i>=256){m[0]=2;m[5]=3;m[10]=4;m[12]=(float)(i-256);}memcpy(p,m,64);return 0;}
static GHR getvc(void*d,u32 s,float*p,u32 n){HOST_CHECK(s==0&&n==34);memcpy(p,vc,sizeof(vc));return 0;}static GHR getpc(void*d,u32 s,float*p,u32 n){HOST_CHECK(s==0&&n==60);memcpy(p,pc,sizeof(pc));return 0;}
static GHR setvc(void*d,u32 s,const float*p,u32 n){HOST_CHECK(s==0&&n==34);memcpy(vc,p,sizeof(vc));return 0;}static GHR setpc(void*d,u32 s,const float*p,u32 n){HOST_CHECK(s==0&&n==60);memcpy(pc,p,sizeof(pc));return 0;}
int main(void){void* dv[119]={0},*tv[20]={0},*lv[5]={0};void** dev=dv,**tx=tv,**dc=lv;int fake;PLChange change;rt=&fake;texture=&tx;decl=&dc;
 dv[58]=get;dv[57]=set;dv[66]=getts;dv[90]=get_fvf;dv[93]=getvs;dv[108]=getps;dv[92]=setvs;dv[107]=setps;dv[38]=getrt;dv[64]=gettex;dv[88]=getdecl;dv[50]=mat;dv[54]=getlightenable;dv[52]=getlight;dv[45]=matrix;dv[95]=getvc;dv[110]=getpc;dv[94]=setvc;dv[109]=setpc;lv[4]=getdecldata;tv[10]=tex_type;tv[17]=tex_desc;
 fvf=0x112;rs[137]=rs[7]=1;rs[9]=2;rs[28]=1;rs[35]=3;float end=1;memcpy(&rs[37],&end,4);ts[0][1]=ts[0][4]=4;ts[0][2]=ts[0][5]=2;ts[0][3]=ts[0][6]=ts[0][28]=ts[1][1]=1;
 for(int i=0;i<136;i++)oldvc[i]=vc[i]=i+0.25f;for(int i=0;i<240;i++)oldpc[i]=pc[i]=i+0.75f;
 pl_dev=&dev;pl_shader[0]=(void*)1;pl_shader[1]=(void*)2;pl_shader[2]=(void*)4;pl_shader[3]=(void*)5;pl_shader[4]=(void*)3;pl_enabled=1;
 HOST_CHECK(pl_begin(&dev,&change)==1&&refs==0&&current_vs==(void*)1&&current_ps==(void*)3&&rs[28]==0);HOST_CHECK(vc[0]==2&&vc[64]==0.5f&&fabsf(vc[69]-1.0f/3)<1e-6&&vc[74]==0.25f);HOST_CHECK(pc[20]==1&&pc[36]==1&&pc[40]==3&&pc[44]==2&&pc[51]==3);HOST_CHECK(pl_restore(&dev,&change));HOST_CHECK(!current_vs&&!current_ps&&rs[28]==1&&!memcmp(vc,oldvc,sizeof(vc))&&!memcmp(pc,oldpc,sizeof(pc)));
 rs[28]=0;fog_queries=0;HOST_CHECK(pl_begin(&dev,&change)==1&&!fog_queries&&pc[32]==0);HOST_CHECK(pl_restore(&dev,&change)&&!rs[28]);rs[28]=1;
 fvf=0x11a;rs[151]=3;pl_debug=1;HOST_CHECK(pl_begin(&dev,&change)==2&&vc[12]==0&&vc[28]==1&&vc[44]==2&&vc[60]==3&&pc[35]==1);HOST_CHECK(pl_restore(&dev,&change));
 ts[1][1]=4;HOST_CHECK(!pl_begin(&dev,&change)&&pl_skip_state==1&&pl_skip_combiner==1&&refs==0);ts[1][1]=1;
 fvf=0x21a;ts[0][11]=1;HOST_CHECK(pl_begin(&dev,&change)==2&&current_vs==(void*)5&&pc[228]==0&&pc[229]==1);HOST_CHECK(pl_restore(&dev,&change));
 ts[0][11]=0;ts[0][1]=ts[0][4]=2;ts[1][1]=4;ts[1][4]=4;ts[1][2]=ts[1][5]=0;ts[1][3]=ts[1][6]=ts[1][28]=ts[2][1]=1;
 HOST_CHECK(pl_begin(&dev,&change)==2&&pc[228]==2&&current_vs==(void*)5&&refs==0);HOST_CHECK(pl_restore(&dev,&change));
 ts[1][1]=13;ts[1][4]=11;ts[1][2]=ts[1][5]=2;ts[1][11]=1;HOST_CHECK(pl_begin(&dev,&change)==2&&pc[228]==1&&pc[230]==1&&refs==0);HOST_CHECK(pl_restore(&dev,&change));
 ts[1][1]=10;ts[1][4]=2;ts[1][2]=ts[1][5]=1;ts[1][3]=2;HOST_CHECK(pl_begin(&dev,&change)==2&&pc[228]==3&&refs==0);HOST_CHECK(pl_restore(&dev,&change));
 fvf=0x212;rs[151]=0;HOST_CHECK(pl_begin(&dev,&change)==1&&current_vs==(void*)4);HOST_CHECK(pl_restore(&dev,&change));
 ts[2][1]=4;ts[2][2]=2;ts[2][3]=1;ts[2][4]=4;ts[2][5]=2;ts[2][6]=1;ts[2][11]=1;ts[2][28]=ts[3][1]=1;
 HOST_CHECK(pl_begin(&dev,&change)==1&&pc[232]==4&&pc[233]==2&&pc[234]==1&&pc[235]==1&&pc[236]==4&&pc[239]==1);HOST_CHECK(pl_restore(&dev,&change));
 ts[2][1]=13;ts[2][4]=2;HOST_CHECK(pl_begin(&dev,&change)==1&&pc[232]==13&&pc[236]==2);HOST_CHECK(pl_restore(&dev,&change));
 ts[2][2]=0x12;HOST_CHECK(!pl_begin(&dev,&change)&&pl_reason==3&&pl_bad_key==0x10201);ts[2][2]=2;
 ts[3][1]=4;HOST_CHECK(!pl_begin(&dev,&change)&&pl_reason==3&&pl_bad_key==0x10301);ts[3][1]=1;ts[2][1]=1;
 /* Same supported two-stage equations with one UV set, rigid and weighted. */
 for(unsigned weighted=0;weighted<2;weighted++){
  fvf=weighted?0x11a:0x112;rs[151]=weighted?3:0;ts[0][11]=ts[1][11]=ts[2][11]=0;
  ts[0][1]=ts[0][4]=2;ts[2][1]=1;
  ts[1][1]=4;ts[1][4]=4;ts[1][2]=ts[1][5]=0;ts[1][3]=ts[1][6]=1;
  HOST_CHECK(pl_begin(&dev,&change)==(int)(weighted+1)&&pc[228]==2&&pc[230]==0);HOST_CHECK(pl_restore(&dev,&change));
  ts[1][1]=13;ts[1][4]=11;ts[1][2]=ts[1][5]=2;
  HOST_CHECK(pl_begin(&dev,&change)==(int)(weighted+1)&&pc[228]==1);HOST_CHECK(pl_restore(&dev,&change));
  ts[1][1]=10;ts[1][4]=2;ts[1][2]=ts[1][5]=1;ts[1][3]=2;
  HOST_CHECK(pl_begin(&dev,&change)==(int)(weighted+1)&&pc[228]==3);HOST_CHECK(pl_restore(&dev,&change));
  ts[2][1]=4;ts[2][4]=2;
  HOST_CHECK(pl_begin(&dev,&change)==(int)(weighted+1)&&pc[232]==4&&pc[235]==0);HOST_CHECK(pl_restore(&dev,&change));
  ts[2][11]=1;HOST_CHECK(!pl_begin(&dev,&change)&&!refs);ts[2][11]=0;ts[2][1]=1;
  ts[1][11]=1;HOST_CHECK(!pl_begin(&dev,&change)&&!refs);ts[1][11]=0;
 }
 fvf=0x11a;rs[151]=3;ts[0][1]=ts[0][4]=4;ts[1][1]=1;lighttype=2;HOST_CHECK(!pl_begin(&dev,&change)&&pl_skip_light==1&&refs==0);lighttype=3;
 fail_bind=1;HOST_CHECK(!pl_begin(&dev,&change)&&pl_fault&&refs==0&&!current_vs&&!current_ps&&rs[28]==1&&!memcmp(vc,oldvc,sizeof(vc))&&!memcmp(pc,oldpc,sizeof(pc)));
 puts("per-pixel mock: rigid/weighted, matrix inverse transpose, material/light upload, fog, unsupported states, failed binding rollback PASS");}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/'test.c').write_text(src);subprocess.run(['cc','-O2','-I',str(r),str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
