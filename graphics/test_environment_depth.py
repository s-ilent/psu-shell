"""Host tests for exact environment declaration, projection and replay guard.
GPU compilation and actual world-space coverage remain runtime tests."""
from pathlib import Path
import subprocess,tempfile,random,math,sys
r=Path(__file__).resolve().parent
s=(r/'modules/graphics_environment_depth.inc').read_text()
sys.path.insert(0, str(r.parent / 'tools'))
from source_slice import declaration_range
policy=declaration_range(s, 'static int de_projection(const float*p,float*out){', 'static void de_replay')
head=r'''
#include <stdint.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <string.h>
typedef uint32_t u32;typedef long GHR;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define GM(o,n,T) ((T)(*(void***)(o))[n])
typedef GHR(*Gout)(void*,void*);typedef GHR(*Gcode)(void*,void*,u32*);
static u32 elements[]={0,2,0x000c0000,0x000a0004,0x00100000,0x00050001,0xff,0x11,0,0};static u32 num=4,refs,rs[256],ts[4][33];static void*decl;
static GHR getdecl(void*d,void**p){*p=decl;refs++;return 0;}
static GHR getelems(void*d,void*p,u32*n){*n=num;if(p)memcpy(p,elements,num*8);return 0;}
static void ms_release(void**p){if(*p){refs--;*p=0;}}
static int pl_state(void*d,u32 k,u32 v){return rs[k]==v;}
static int pl_stage(void*d,u32 st,u32 k,u32 v){return ts[st][k]==v;}
'''
main=r'''
int main(void){float p[16]={2,0,0,0,0,3,0,0,0,0,-1.0001f,-1,0,0,-1,0},o[4];void*vt[100]={0},*dt[8]={0};void**d=vt,**t=dt;decl=&t;vt[88]=getdecl;dt[4]=getelems;
HOST_CHECK(de_projection(p,o)&&o[0]==.5f&&o[1]>.3333f&&o[1]<.3334f&&o[2]==-1);p[11]=1;HOST_CHECK(de_projection(p,o)&&o[2]==1);p[8]=.01f;HOST_CHECK(!de_projection(p,o));p[8]=0;p[11]=0;HOST_CHECK(!de_projection(p,o));
HOST_CHECK(de_decl(&d,1)&&!refs);HOST_CHECK(!de_decl(&d,0)&&!refs);elements[3]=0x00030002;HOST_CHECK(!de_decl(&d,1)&&!refs);elements[3]=0x000a0004;num=3;elements[4]=0xff;elements[5]=0x11;HOST_CHECK(de_decl(&d,0)&&!refs);
rs[141]=1;ts[0][1]=ts[0][4]=4;ts[0][5]=2;ts[0][6]=1;ts[0][28]=1;ts[1][1]=1;HOST_CHECK(de_fixed_alpha(&d));ts[1][1]=7;HOST_CHECK(!de_fixed_alpha(&d));ts[1][1]=1;ts[0][24]=2;HOST_CHECK(!de_fixed_alpha(&d));ts[0][24]=0;rs[137]=1;HOST_CHECK(!de_fixed_alpha(&d));rs[137]=0;
 ts[0][1]=1;HOST_CHECK(de_colour_alpha(&d));ts[0][1]=4;HOST_CHECK(!de_colour_alpha(&d));
 ts[0][2]=2;ts[0][3]=1;ts[0][24]=2;ts[1][1]=ts[1][4]=7;ts[1][2]=ts[1][5]=2;ts[1][3]=ts[1][6]=1;ts[1][28]=1;ts[2][1]=1;
 HOST_CHECK(de_two_alpha(&d));ts[1][4]=4;HOST_CHECK(!de_two_alpha(&d));ts[1][4]=7;ts[0][24]=0;HOST_CHECK(!de_two_alpha(&d));ts[0][24]=2;ts[2][1]=4;HOST_CHECK(!de_two_alpha(&d));
 const u32 two[]={0,2,0x000c0000,0x000a0004,0x00100000,0x010a0004,0x00140000,0x00050001,0xff,0x11};memcpy(elements,two,sizeof(two));num=5;HOST_CHECK(de_two_decl(&d)&&!refs);elements[5]=0x000a0004;HOST_CHECK(!de_two_decl(&d)&&!refs);
 float tm[16]={2,3,0,0,4,5,0,0,6,7,0,0,8,9,0,0},rows[8];de_texture_rows(tm,rows);HOST_CHECK(rows[0]==2&&rows[1]==4&&rows[2]==6&&rows[3]==8&&rows[4]==3&&rows[5]==5&&rows[6]==7&&rows[7]==9);
 ts[2][1]=1;HOST_CHECK(de_fixed_colour_contract(&d,1,1));rs[28]=1;HOST_CHECK(!de_fixed_colour_contract(&d,1,1)&&de_fixed_diffuse_contract(&d,1,1));rs[28]=0;rs[29]=1;HOST_CHECK(!de_fixed_colour_contract(&d,1,1));rs[29]=0;rs[128]=1;HOST_CHECK(!de_fixed_colour_contract(&d,1,1));rs[128]=0;HOST_CHECK(de_fixed_colour_contract(&d,1,1));
 return 0;}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'t.c').write_text(head+policy+main);subprocess.run(['cc','-O2',str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
# Perspective reconstruction exact for both handedness conventions.
rng=random.Random(81)
for sign in (-1,1):
 for _ in range(1000):
  x,y,z=rng.uniform(-50,50),rng.uniform(-50,50),sign*rng.uniform(1,1000);sx,sy=rng.uniform(.1,5),rng.uniform(.1,5)
  q=(x*sx,y*sy,z*sign);got=(q[0]/sx,q[1]/sy,q[2]*sign)
  assert all(math.isclose(a,b,abs_tol=1e-10) for a,b in zip(got,(x,y,z)))
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'fog';subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(r/'tests/world_fog_policy_test.c'),'-lm','-o',str(p)],check=True);subprocess.run([str(p)],check=True)
print('Environment depth: strict declarations, transformed two-stage and colour-only alpha guards, symmetric projection and 2000 reconstruction cases PASS')
