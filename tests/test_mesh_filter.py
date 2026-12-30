"""Exercise actual native mesh filter wrapper and ABI; no GPU execution."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import tempfile, subprocess, re, struct, sys
ROOT=_REPO_ROOT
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
typedef uint32_t u32;typedef void* HANDLE;
#define WIN
static u32 render_generation=1;static int render_ready=1,render_scene_open=1;static void*render_device;
typedef u32(*RenderRelease)(void*);
static void **render_vtable(void*o){return *(void***)o;}
static int logs;
static char *put(char*p,const char*e,const char*s){return p;}static char *dec(char*p,const char*e,u32 n){return p;}static void emit(const char* area, char*a, char*b, u32 n){logs++;}
'''
body=r'''
typedef struct {void **vt;u32 type,levels,usage;int refs;} Obj;
static void *dv[91],*tv[19];static Obj dev={dv},other={dv},tex[8];
static u32 states[8][11],expected[8][11],depth=1,fvf=0x112,cap=16,filters=0x400,behavior=0,expected_mask;
static int cap_calls,draw_calls,sets,queries,min_sets,max_sets,desc_calls,draw_result,fail_max,fail_min,fail_restore,fail_fvf;
static int creation(void*d,void*p){*(MeshFilterCreation*)p=(MeshFilterCreation){0,1,0,behavior};return 0;}
static int caps(void*d,void*p){u32*a=p;cap_calls++;a[16]=filters;a[27]=cap;return 0;}
static int get_state(void*d,u32 s,u32*out){HOST_CHECK(s==7);queries++;*out=depth;return 0;}
static int get_fvf(void*d,void*p){*(u32*)p=fvf;return fail_fvf?-1:0;}
static int get_tex(void*d,u32 s,void**p){queries++;HOST_CHECK(s<8);if(!tex[s].levels){*p=0;return 0;}tex[s].refs++;*p=&tex[s];return 0;}
static u32 release(void*o){Obj*t=o;HOST_CHECK(t->refs>0);return --t->refs;}
static u32 type(void*o){return ((Obj*)o)->type;}
static u32 levels(void*o){return ((Obj*)o)->levels;}
static int desc(void*o,u32 l,void*p){HOST_CHECK(!l);desc_calls++;*(MeshFilterDesc*)p=(MeshFilterDesc){21,1,((Obj*)o)->usage,0,0,0,256,256};return 0;}
static int get_sampler(void*d,u32 s,u32 k,u32*out){HOST_CHECK(s<8&&k<11);*out=states[s][k];return 0;}
static int set_sampler(void*d,u32 s,u32 k,u32 v){HOST_CHECK(s<8&&(k==6||k==10));sets++;if(k==10)max_sets++;else min_sets++;if(s==0&&((k==10&&v==mf_limit&&fail_max)||(k==6&&v==3&&fail_min)))return -1;if(s==0&&fail_restore&&k==6&&v==2)return -1;states[s][k]=v;return 0;}
static int draw(void*d,u32 t,int b,u32 m,u32 v,u32 s,u32 c){HOST_CHECK(t==4||t==5||t==2);HOST_CHECK(b==-3&&m==4&&v==100&&s==8&&c==9);draw_calls++;for(int i=0;i<8;i++){HOST_CHECK(!tex[i].refs);if(expected_mask&(1u<<i))HOST_CHECK(states[i][6]==3&&states[i][10]==mf_limit);else HOST_CHECK(!memcmp(states[i],expected[i],sizeof states[i]));}return draw_result;}
static void init(void){for(int i=0;i<8;i++){tex[i]=(Obj){tv,3,4,0,0};states[i][5]=states[i][6]=states[i][7]=2;states[i][10]=1;}tex[1].usage=1;tex[2].levels=1;states[2][7]=0;states[3][6]=1;states[4][10]=32;tex[5].type=4;tex[6].levels=0;states[7][7]=1;memcpy(expected,states,sizeof states);}
static void run(void*d,u32 t,u32 mask){expected_mask=mask;int before=draw_calls;HOST_CHECK(hook_mesh_indexed(d,t,-3,4,100,8,9)==draw_result&&draw_calls==before+1);if(!fail_restore)HOST_CHECK(!memcmp(states,expected,sizeof states));for(int i=0;i<8;i++)HOST_CHECK(!tex[i].refs);}
int main(void){dv[7]=caps;dv[9]=creation;dv[58]=get_state;dv[64]=get_tex;dv[68]=get_sampler;dv[69]=set_sampler;dv[82]=draw;dv[90]=get_fvf;tv[2]=release;tv[10]=type;tv[13]=levels;tv[17]=desc;render_device=&dev;init();
 mf_live_enabled=0;run(&dev,5,0);HOST_CHECK(!cap_calls&&!queries&&!sets&&!mf_draws);
 mf_live_enabled=1;run(&dev,5,133);HOST_CHECK(mf_limit==16&&cap_calls==1&&mf_draws==1&&mf_samplers==3);
 states[0][10]=mf_limit;memcpy(expected,states,sizeof states);int before_max=max_sets,before_desc=desc_calls;run(&dev,5,133);HOST_CHECK(max_sets-before_max==4&&desc_calls-before_desc==4);states[0][10]=1;memcpy(expected,states,sizeof states);
 /* Native modes 6/7/8: anisotropic minification, max=1, all three mip policies. */
 for(u32 mip=0;mip<=2;mip++){
  states[0][6]=3;states[0][7]=mip;states[0][10]=1;memcpy(expected,states,sizeof states);
  int a=min_sets,b=max_sets;run(&dev,5,133);HOST_CHECK(min_sets-a==4&&max_sets-b==6);
  states[0][10]=16;memcpy(expected,states,sizeof states);a=min_sets;b=max_sets;int ds=desc_calls;run(&dev,5,132);HOST_CHECK(min_sets-a==4&&max_sets-b==4&&desc_calls-ds==3);
  states[0][10]=8;memcpy(expected,states,sizeof states);a=min_sets;b=max_sets;run(&dev,5,133);HOST_CHECK(min_sets-a==4&&max_sets-b==6);
  states[0][10]=1;memcpy(expected,states,sizeof states);a=min_sets;fail_max=1;run(&dev,5,132);fail_max=0;HOST_CHECK(min_sets-a==4);
  mf_live_enabled=0;a=sets;run(&dev,5,0);HOST_CHECK(sets==a);mf_live_enabled=1;
 }
 init();mf_toggle(0);mf_toggle(1);run(&dev,5,133);run(&dev,5,133);
 /* Check every ordinary/RT/DS usage and native filter combination, including
    unsupported filter values, invalid max=0 and already-sufficient max. */
 unsigned policy_checks=0;
 for(u32 u=0;u<8;u++)for(u32 mag=0;mag<5;mag++)for(u32 min=0;min<5;min++)for(u32 mip=0;mip<4;mip++)for(u32 max=0;max<=32;max++){
  int want=!(u&3)&&mag==2&&(min==2||min==3)&&mip<=2&&max>0&&max<=16&&(min!=3||max!=16);
  HOST_CHECK(mf_eligible(u,mag,min,mip,max)==want);policy_checks++;
 }
 printf("%u sampler policy combinations PASS\n",policy_checks);
 mf_live_enabled=0;int before_queries=queries,before_sets=sets;run(&dev,5,0);HOST_CHECK(queries==before_queries&&sets==before_sets&&mf_draws==2);mf_live_enabled=1;draw_result=-5;run(&dev,4,133);HOST_CHECK(cap_calls==1&&mf_draws==2);draw_result=0;
 fail_min=1;run(&dev,5,132);fail_min=0;fail_max=1;run(&dev,5,132);fail_max=0;
 depth=0;run(&dev,5,0);depth=1;fvf=4;run(&dev,5,0);fvf=0;run(&dev,5,133);fail_fvf=1;run(&dev,5,0);fail_fvf=0;
 mf_toggle(0);run(&dev,5,0);HOST_CHECK(!mf_draws&&!mf_samplers);mf_toggle(1);run(&dev,5,133);HOST_CHECK(mf_draws==1&&mf_samplers==3);
 int q=queries,s=sets;run(&other,5,0);run(&dev,2,0);render_ready=0;run(&dev,5,0);render_ready=1;render_scene_open=0;run(&dev,5,0);render_scene_open=1;HOST_CHECK(queries==q&&sets==s);
 cap=8;render_generation++;run(&dev,5,133);HOST_CHECK(mf_limit==8&&cap_calls==2);filters=0;render_generation++;run(&dev,5,0);HOST_CHECK(!mf_limit);filters=0x400;behavior=4;render_generation++;run(&dev,5,0);HOST_CHECK(!mf_limit);behavior=0;cap=1;render_generation++;run(&dev,5,0);HOST_CHECK(!mf_limit);cap=32;render_generation++;run(&dev,5,133);HOST_CHECK(mf_limit==16);
 fail_restore=1;run(&dev,5,133);HOST_CHECK(mf_fault);fail_restore=0;init();s=sets;run(&dev,5,0);HOST_CHECK(sets==s);render_generation++;run(&dev,5,133);HOST_CHECK(!mf_fault);
 printf("%d original draws; caps, sampler eligibility, error forwarding, scoped restore, loss/reset, and reference balance PASS\n",draw_calls);return 0;
}
'''
abi=r'''
typedef unsigned long u32;typedef void* HANDLE;
#define WIN __stdcall
u32 render_generation;int render_ready,render_scene_open;void*render_device;
typedef u32(WIN *RenderRelease)(void*);
static void **render_vtable(void*o){return *(void***)o;}
extern char *put(char*,const char*,const char*),*dec(char*,const char*,u32);extern void emit(const char*,char*,char*,u32);
'''
src=(ROOT/'modules/mesh_filter.inc').read_text()
with tempfile.TemporaryDirectory() as d:
 p=Path(d);c=p/'test.c';c.write_text(head+src+body)
 subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined',str(c),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
 c.write_text(abi+src+'\n__declspec(dllexport) void*get_hook(void){return hook_mesh_indexed;}\n')
 obj=p/'abi.obj';subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/O2','/GS-','/TC','/Zl',str(c),'/Fo'+str(obj)],check=True)
 dis=subprocess.check_output(['objdump','-dr','-Mintel',str(obj)],text=True);assert re.search(r'ret\s+0x1c',dis),dis
 print('x86 indexed draw stdcall RET 28 PASS')
if '--exe' in sys.argv:
 b=Path(sys.argv[sys.argv.index('--exe')+1]).read_bytes();pe=struct.unpack_from('<I',b,0x3c)[0];sec=pe+24+struct.unpack_from('<H',b,pe+20)[0];sections=[struct.unpack_from('<8s4I',b,sec+i*40) for i in range(struct.unpack_from('<H',b,pe+6)[0])]
 profile=(ROOT/'profiles/aoti_offline.h').read_text() if (ROOT/'profiles/aoti_offline.h').exists() else (ROOT/'profiles/af-spans.h').read_text()
 for name in ['A','B']:
  a=int(re.search(r'#define PSU_MESH_INDEXED_'+name+r'_SITE (0x[0-9a-fA-F]+)',profile)[1],16)-0x400000-12
  expected=bytes(int(x,16) for x in re.search(r'#define PSU_MESH_INDEXED_'+name+r'_SIG \{([^}]+)\}',profile)[1].split(','))
  assert any(va<=a and a+len(expected)<=va+rs and b[raw+a-va:raw+a-va+len(expected)]==expected for _,vs,va,rs,raw in sections),name
 print('2 native 18-byte argument/call signatures PASS')
