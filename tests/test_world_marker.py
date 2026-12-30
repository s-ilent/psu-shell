"""Exercise pre-clip marker argument mapping; no game runtime required."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
from pathlib import Path
import tempfile,subprocess
s=source();part=s[s.index('static int map_world_marker'):s.index('static u8 world_marker_seen')]
head='''#include <stdint.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <math.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
static int eligible(u32 w,u32 h){return psu_ui_scaled_display(w,h);}
static u32 bits(float f){union{u32 u;float f;} v;v.f=f;return v.u;}
static float fl(u32 u){union{u32 u;float f;} v;v.u=u;return v.f;}
'''
main='''
int main(void){int n=0;u32 widths[]={1920,2560,3840,7680},heights[]={1080,1440,2160,4320};
 for(unsigned pct=50;pct<=100;pct+=25)for(int r=0;r<4;r++)for(int i=0;i<100;i++){
   ui_scale_percent=pct;
   float scale=(float)heights[r]/720*(pct/100.f);u32 a[9]={bits(1000),bits(500),bits(22),bits(22),0x12345678,0x87654321,0xdeadbeef,0x01234567,bits(i/100.f)},before[9];memcpy(before,a,sizeof(a));
   HOST_CHECK(map_world_marker(a,widths[r],heights[r]));
   HOST_CHECK(a[0]==before[0]&&a[1]==before[1]&&a[4]==before[4]&&a[5]==before[5]&&a[6]==before[6]&&a[7]==before[7]);
   HOST_CHECK(fl(a[2])==22*scale&&fl(a[3])==22*scale&&fabsf(fl(a[8])-i/100.f*scale)<1e-5f);n++;
 }
 u32 a[9]={bits(1000),bits(500),bits(22),bits(22),1,2,3,4,bits(.25)},before[9];memcpy(before,a,sizeof(a));
 HOST_CHECK(!map_world_marker(a,1280,720)&&!memcmp(a,before,sizeof(a)));n++;
 HOST_CHECK(!map_world_marker(a,1279,1200)&&!memcmp(a,before,sizeof(a)));n++;
 HOST_CHECK(!map_world_marker(a,32768,18432)&&!memcmp(a,before,sizeof(a)));n++;
 for(int j=0;j<5;j++){int idx[]={0,1,2,3,8};u32 old=a[idx[j]];a[idx[j]]=bits(NAN);memcpy(before,a,sizeof(a));HOST_CHECK(!map_world_marker(a,3840,2160)&&!memcmp(a,before,sizeof(a)));a[idx[j]]=old;n++;}
 printf("%d pre-clip marker mapping cases PASS\\n",n);return 0;}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(head+part+main);subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-std=c99','-O2',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
