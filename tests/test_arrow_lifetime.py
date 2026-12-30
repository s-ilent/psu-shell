"""Exercise actual hook_vertices on host with mocked game state and draw sink."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
from pathlib import Path
import tempfile, subprocess
s=source();policy=s[s.index('static int anchor_delta'):s.index('static const u32 menu_outer')];hook=s[s.index('static void __cdecl hook_vertices'):s.index('static __declspec(noinline) u32 __cdecl log_mode')].replace('__cdecl ','')
for addr,name in [('0x9affd0','format_value'),('0xa6c750','width'),('0xa6c754','height')]:hook=hook.replace('*(volatile u32*)'+addr,name)
preamble=r'''
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
typedef uint32_t u32; typedef void *HANDLE;
#define EXPERIMENT 13
#define WORLD_DIALOGUE 1
#define WORLD_LABELS 1
#define WORLD_REFINEMENT 1
#define RADAR_REFINEMENT 0
static u32 format_value=2,width=3840,height=2160,anchor_offset_known=1,anchor_offset_active=1;
static u32 g_draw_flags=0,g_draw_logical=0,g_draw_project=1,g_draw_site=0x5727f2;
typedef struct {u32 flags,logical,update_site,vtable,selectable,dialogue_arrow;float dialogue_x,dialogue_y;u32 levelup_valid,levelup_w,levelup_h;float levelup_x,levelup_y;} Project;
static Project project={0,0,0x5727a7,0,0,1,1800,500};
static int creation_valid=0;
static int creation_current_anchor(u32 p,float *x,float *y){if(!creation_valid||p!=1)return 0;*x=219;*y=378;return 1;}
static Project *find_project(u32 k){return k?&project:0;}
static u32 samples;static int no_sample;
static int csd_sample_take(u32 a,u32 b,u32 c,u32 d,u32 e){if(no_sample||samples==4)return 0;++samples;return 1;}
static int eligible(u32 w,u32 h){return psu_ui_scaled_display(w,h);}
static HANDLE GetProcessHeap(void){return (HANDLE)1;}
static void *HeapAlloc(HANDLE h,u32 flags,u32 n){return malloc(n);}
static void HeapFree(HANDLE h,u32 flags,void *p){free(p);}
static u32 floatbits(float f){union {u32 u;float f;} v;v.f=f;return v.u;}
static float actual_x,actual_y;
static void real_draw(u32 p,const void *v,u32 n,float d){const float *f=v;actual_x=f[0];actual_y=f[1];}
static void announce(void){}
static char *put_char(char *p,const char *limit,char c){return p;}
static char *put(char *p,const char *limit,const char *s){return p;}
static char *hex(char *p,const char *limit,u32 n){return p;}
static char *dec(char *p,const char *limit,u32 n){return p;}
static void emit(const char* area, char *p, char *e, u32 capacity){}
'''
main=r'''
int main(void){float v[20]={1900,510,0,0,0,1910,510,0,0,0,1900,517,0,0,0,1910,517,0,0,0};
 for(int i=0;i<100;i++){hook_vertices(1,v,4,0);HOST_CHECK(fabsf(actual_x-2100)<.001f&&fabsf(actual_y-530)<.001f);}
 HOST_CHECK(samples==4);no_sample=1;hook_vertices(1,v,4,0);HOST_CHECK(fabsf(actual_x-2100)<.001f);
 project.dialogue_arrow=0;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==1900&&actual_y==510);
 project.dialogue_arrow=1;g_draw_site=0x5727f3;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==1900);
 g_draw_site=0x5727f2;width=1280;height=720;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==1900);
 puts("104 arrow draw-lifetime checks PASS (including exhausted and absent diagnostic sample slots)");
 width=3840;height=2160;project.dialogue_arrow=3;g_draw_site=0x5727f2;
 v[0]=2082;v[1]=1102;
 for(int i=0;i<100;i++){hook_vertices(1,v,4,0);HOST_CHECK(fabsf(actual_x-2406)<.001f&&fabsf(actual_y-1146)<.001f);}
 width=1280;height=720;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==2082&&actual_y==1102);
 puts("101 centered arrow draw and native-passthrough checks PASS");
 /* Recorded steady-state character editor x/y bounds, with nonzero height
    supplied synthetically; the recorded animation sample is degenerate in y. */
 width=3840;height=2160;g_draw_site=0x64dd20;g_draw_flags=0x80000014;project.flags=g_draw_flags;project.update_site=0x5a93b8;project.dialogue_arrow=0;creation_valid=1;
 v[0]=219;v[1]=378;v[5]=498;v[6]=378;v[10]=219;v[11]=402;v[15]=498;v[16]=402;
 for(int i=0;i<100;i++){hook_vertices(1,v,4,0);HOST_CHECK(fabsf(actual_x-219)<.001f&&fabsf(actual_y-378)<.001f);}
 v[0]=498;v[1]=402;hook_vertices(1,v,4,0);HOST_CHECK(fabsf(actual_x-1056)<.001f&&fabsf(actual_y-450)<.001f);
 project.update_site=0x493bfa;hook_vertices(1,v,4,0);HOST_CHECK(fabsf(actual_x-1056)<.001f);
 g_draw_project=2;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==498&&actual_y==402);
 g_draw_project=1;creation_valid=0;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==498);
 creation_valid=1;g_draw_flags=0x18;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==498);
 g_draw_flags=0x80000014;project.update_site=0x64dcf4;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==498);
 project.update_site=0x5a93b8;width=1280;height=720;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==498);
 puts("107 creator draw-lifetime and scope checks PASS");
 width=3840;height=2160;g_draw_site=0x5959be;g_draw_flags=0;project.update_site=0x595947;project.levelup_valid=1;project.levelup_w=width;project.levelup_h=height;project.levelup_x=1000;project.levelup_y=800;
 v[0]=1010;v[1]=780;v[5]=1020;v[6]=780;v[10]=1010;v[11]=790;v[15]=1020;v[16]=790;
 for(int i=0;i<100;i++){hook_vertices(1,v,4,0);HOST_CHECK(fabsf(actual_x-1030)<.001f&&fabsf(actual_y-740)<.001f);}
 project.levelup_valid=0;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==1010&&actual_y==780);
 project.levelup_valid=1;project.levelup_w=1920;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==1010);
 project.levelup_w=width;g_draw_flags=8;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==1010);
 g_draw_flags=0;project.update_site=0x493bfa;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==1010);
 project.update_site=0x595947;g_draw_site=0x64dd20;creation_valid=0;hook_vertices(1,v,4,0);HOST_CHECK(actual_x==1010);
 puts("105 level-up draw-lifetime and scope checks PASS");return 0;}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(preamble+policy+hook+main);subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-std=c99','-O2',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
