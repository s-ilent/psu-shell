"""Host exercise of the actual inverse speaker mapping (not native rendering)."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
from pathlib import Path
import tempfile,subprocess
s=source();p=s[s.index('static int anchor_delta'):s.index('/* A window\'s layout coordinate space')];t=s[s.index('/* Tail geometry is generated'):s.index('#include "ui_scale.h"')]
head='''#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <string.h>
typedef uint32_t u32;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define WORLD_DIALOGUE 1
#define HOST_TEST 1
#define __cdecl
typedef unsigned char u8;
static u32 anchor_offset_known=1,anchor_offset_active=1;
'''
main=r'''
static u32 bits(float f){u32 u;memcpy(&u,&f,4);return u;}
static const float *expected_base;
static float *native_sub(float *dst,const float *projected,const float *base){
 HOST_CHECK(base==expected_base);dst[0]=projected[0]-base[0];dst[1]=projected[1]-base[1];return dst;
}
int main(void){
 u32 obj[0x128/4]={0},save[0x128/4];int n=0;
 u32 classes[]={0x8b91e4,0x8b9384,0x8b94a4,0x8b96ec};
 for(unsigned pct=50;pct<=100;pct+=25)for(int j=0;j<4;j++)for(int i=0;i<101;i++)for(int k=2;k<=3;k++){
  ui_scale_percent=pct;
  u32 w=1280*k,h=720*k;float a=1000+i*3.7f,b=400+i*2.4f,x=1500,y=900,px,py,dx,dy;
  obj[0]=classes[j];obj[0x98/4]=1;obj[0x124/4]=0x34;obj[0xe0/4]=bits(x);obj[0xe4/4]=bits(y);obj[0xfc/4]=bits(a);obj[0x100/4]=bits(b);obj[0x11c/4]=bits(100);obj[0x120/4]=bits(100);
  memcpy(save,obj,sizeof obj);HOST_CHECK(dialogue_tail_target(obj,w,h,&px,&py));HOST_CHECK(!memcmp(save,obj,sizeof obj));
  HOST_CHECK(bubble_delta(w,h,a,b,&dx,&dy));HOST_CHECK(fabsf(ui_axis_map(px,dx,w,1280)-x)<.001f&&fabsf(ui_axis_map(py,dy,h,720)-y)<.001f);
  /* Actual ABI adapter with native argument order and a two-float stack
    base. Sanitizers catch the historical out-of-bounds owner recovery. */
 for(int pass=0;pass<3;pass++){
  float base[2]={a+pass*17,b+pass*29},dst[2];expected_base=base;
  HOST_CHECK(tail_subtract(native_sub,dst,(const float*)((const unsigned char*)obj+0xe0),base,w,h)==dst);
  HOST_CHECK(fabsf(dst[0]-(px-base[0]))<.001f&&fabsf(dst[1]-(py-base[1]))<.001f);
  HOST_CHECK(tail_subtract(native_sub,dst,(const float*)((const unsigned char*)obj+0xe0),base,1280,720)==dst);
  HOST_CHECK(dst[0]==x-base[0]&&dst[1]==y-base[1]);n+=2;
 }
 /* Native 70% animated direction, starting at the scaled body centre.
     Its mapped endpoint must interpolate towards the real speaker. */
  float bx=a+45,by=b+20,baseX=ui_axis_map(bx,dx,w,1280),baseY=ui_axis_map(by,dy,h,720),factor=.7f*i/100;
  HOST_CHECK(fabsf(ui_axis_map(bx+(px-bx)*factor,dx,w,1280)-(baseX+(x-baseX)*factor))<.001f);
  HOST_CHECK(fabsf(ui_axis_map(by+(py-by)*factor,dy,h,720)-(baseY+(y-baseY)*factor))<.001f);n++;
 }
 for(int i=0;i<10;i++){
  u32 w=3840,h=2160;float x,y;memcpy(obj,save,sizeof obj);
  if(i==0)obj[0]=0x8b95c4;else if(i==1)obj[0]=0;else if(i==2)obj[0x98/4]=3;else if(i==3)obj[0x124/4]=2;else if(i==4)obj[0x124/4]=8;else if(i==5)obj[0xe0/4]=bits(NAN);else if(i==6)obj[0xe4/4]=bits(-1);else if(i==7)obj[0xfc/4]=bits(INFINITY);else if(i==8){w=1280;h=720;}else h=4320; /* unsupported portrait raster */
  HOST_CHECK(!dialogue_tail_target(obj,w,h,&x,&y));n++;
 }
 /* Exercise the paired mapping in each coordinate domain independently of
    the tail. The output values remain unchanged on a rejected snapshot. */
 for(unsigned pct=50;pct<=100;pct+=25)for(int k=2;k<=6;k++)for(int a=0;a<5;a++)for(int i=0;i<101;i++){
  ui_scale_percent=pct;
  u32 w=1280*k,h=720*k;float dx=(w-1280.f)*(.075f+a*.2f),dy=(h-720.f)*(.075f+a*.2f);
  float x=(float)(i*91-2500),y=(float)(i*51-1300),sx,sy,rx,ry;OwnerTransform t;
  HOST_CHECK(make_owner_transform(&t,11,w,h,dx,dy));HOST_CHECK(owner_map_point(&t,w,h,x,y,&sx,&sy));
  HOST_CHECK(owner_unmap_point(&t,w,h,sx,sy,&rx,&ry));HOST_CHECK(fabsf(rx-x)<.004f&&fabsf(ry-y)<.004f);
  HOST_CHECK(!owner_map_point(&t,w+1280,h+720,x,y,&rx,&ry));HOST_CHECK(!owner_unmap_point(&t,w+1280,h+720,sx,sy,&rx,&ry));n++;
 }
 printf("%d tail inverse mapping, interpolation, owner isolation and guard checks PASS\n",n);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'test.c';f.write_text(head+p+t+main);subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie',str(f),'-o',str(f.with_suffix(''))],check=True);subprocess.run([str(f.with_suffix(''))],check=True)
