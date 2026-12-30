"""Exercise actual shared window transform, queue snapshots and both draw hooks.
Host-only; synthetic windows/geometry, no claim of native mission results validation.
"""
from _repo import ROOT as _REPO_ROOT
from source_slice import declaration_range, host_font_queue
from pathlib import Path
import tempfile, subprocess
ROOT=_REPO_ROOT
render = (ROOT/'modules/render_hooks.inc').read_text()
site_index = (ROOT/'modules/profile_config.inc').read_text().split('/* Both UI draw inventories',1)[1]
site_index = '/* Both UI draw inventories' + site_index
raw = declaration_range(render, 'static __declspec(noinline) void __cdecl hook_raw',
                        'static __declspec(naked) void hook_bubble_raw')
csd = declaration_range(render, 'static void __cdecl hook_vertices',
                        'static __declspec(noinline) u32 __cdecl log_mode')
compare = declaration_range((ROOT/'modules/projects.inc').read_text(), 'static void record_job_project',
                            'static void record_selectable').rsplit('#endif',1)[0]
head=r'''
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
#include <string.h>
typedef uint32_t u32;typedef uint8_t u8;typedef void *HANDLE;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define EXPERIMENT 13
#define WORLD_DIALOGUE 1
#define WORLD_LABELS 1
#define WORLD_REFINEMENT 1
#define RADAR_REFINEMENT 0
#define OWNER_SCOPE 1
#define ICON_QUEUE_SCOPE 1
#define HOST_TEST 1
#define __declspec(x)
#define __cdecl
#include "profiles/aoti_offline.h"
#include "core/trace_samples.h"
static u32 format_value=2,width=3840,height=2160,anchor_offset_known=1,anchor_offset_active=1;
static u32 g_draw_flags=0,g_draw_logical=0,g_draw_project=1,g_draw_site=0x5c7345;
static u32 test_site=PSU_FONT_DRAW_SITE_B,raw_sites[]={0x4b73da,PSU_FONT_DRAW_SITE_B,PSU_VA_5759E3,PSU_VA_575A86,PSU_VA_575B26,0x586acd,0x588b89,0x589855,0x58a5d1,0x58ef2d,0x58f04f,0x58f171,0x5a6147,0x5c19c5,0x5d3d51,0x64866e};
static u32 ui_site_index(const u32 *sites,u32 count,u32 site);
static u8 raw_samples[COUNT(raw_sites)],raw_scaled_samples[COUNT(raw_sites)];
static u32 bubble_valid=0,move_valid=0,menu_scope_active;
static float bubble_x,bubble_y,move_x,move_y;
static u32 creation_owner,creation_live;
static int creation_current_anchor(u32 p,float*x,float*y){if(!creation_live||(p&&p!=1))return 0;*x=219;*y=378;return 1;}
static int creation_input_anchor(float*x,float*y){return 0;}
typedef struct {u32 flags,logical,update_site,vtable,selectable,dialogue_arrow;float dialogue_x,dialogue_y;u32 levelup_valid,levelup_w,levelup_h;float levelup_x,levelup_y;u32 owner,choice_w,choice_h,project;float choice_dx,choice_dy;} Project;
static Project project={0,0,0x5c7253,0x8bf89c};
static Project parent_project;
static u32 compare_obj[0x178/4], compare_parent[0x308/4];
static Project *find_project(u32 k){return k==1?&project:k==2?&parent_project:0;}
static u32 sample_enabled,sample_calls;
static int csd_sample_take(u32 a,u32 b,u32 c,u32 d,u32 e){sample_calls++;return sample_enabled!=0;}
static int eligible(u32 w,u32 h){return psu_ui_scaled_display(w,h);}
static HANDLE GetProcessHeap(void){return (HANDLE)1;}
static u32 allocations,frees,fail_alloc;
static void *HeapAlloc(HANDLE h,u32 flags,u32 n){allocations++;return fail_alloc?0:malloc(n);}
static void HeapFree(HANDLE h,u32 flags,void *p){frees++;free(p);}
static u32 floatbits(float f){union{u32 u;float f;}v;v.f=f;return v.u;}
static float out[80];
static void real_draw(u32 p,const void *v,u32 n,float d){memcpy(out,v,n*(format_value==1?3:5)*4);}
static void announce(void){}
static char *put_char(char *p,const char *limit,char c){return p;}
static char *put(char *p,const char *limit,const char *s){return p;}
static char *hex(char *p,const char *limit,u32 n){return p;}
static char *dec(char *p,const char *limit,u32 n){return p;}
static void emit(const char* area, char *p, char *e, u32 capacity){}
/* Redirect exactly the native globals read by the host-tested draw paths. */
#undef PSU_SCREEN_WIDTH
#undef PSU_SCREEN_HEIGHT
#undef PSU_VERTEX_FORMAT
#define PSU_SCREEN_WIDTH ((uintptr_t)&width)
#define PSU_SCREEN_HEIGHT ((uintptr_t)&height)
#define PSU_VERTEX_FORMAT ((uintptr_t)&format_value)
static void *_ReturnAddress(void){return (void*)(uintptr_t)(test_site+5);}
static void *_AddressOfReturnAddress(void){static u32 stack[21];return stack;}
#include "modules/geometry_policy.inc"
#include "modules/owner_scope.inc"
static OwnerTransform menu_owner_scope;
static u32 menu_scope_depth;
#include "modules/icon_queue.inc"
'''
main=r'''
int main(void){
 u32 obj[0x16f8/4]={0},g[24]={0},stack[160]={0};int n=0;
 obj[0]=0x8bf89c;obj[0x88/4]=0x8bf894;obj[0x90/4]=1;obj[0xac/4]=1;project.owner=(u32)(uintptr_t)obj;
 float v[20]={241,209,7,.25,.5,261,209,7,.75,.5,241,229,7,.25,1,261,229,7,.75,1};
 const u32 direct[]={0x5c6a57,0x5c6ac6,0x5c6b35,0x5c6bcd,0x5c6ca5,0x5c6d40,0x5c6db4,0x5c6e3e,0x5c6eb3};
 const u32 indirect[]={0x5c6faf,0x5c6fd0,0x5c701d,0x5c70a1,0x5c70ee,0x5c710f,0x5c7148,0x5c7169};
 for(int i=0;i<117;i++){
   begin_owner_text(obj,width,height);HOST_CHECK(owner_scope.kind==23);
   stack[0]=0x4b8753;stack[0x13c/4]=i%17<9?direct[i%17]:0x5672ef;
   stack[(0x13c+0x9c)/4]=i%17<9?0:indirect[i%17-9];
   g[0x54/4]=0x100000+i*60;tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);
   HOST_CHECK(glyph_owner_transform.kind==23);hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-147)<.001f&&fabsf(out[1]-303)<.001f&&out[2]==7&&out[3]==.25f);
   hook_vertices(1,v,4,0);HOST_CHECK(fabsf(out[0]-147)<.001f&&fabsf(out[1]-303)<.001f&&out[2]==7&&out[3]==.25f);n++;
 }
 /* A later unscoped glyph reusing the slot must not inherit the old transform. */
 tag_glyph(stack,g);identify_glyph(g[0x54/4]);HOST_CHECK(!glyph_owner_transform.kind);hook_raw(1,v,4,0);HOST_CHECK(out[0]==241);n++;
 begin_owner_text(obj,width,height);tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);width=1920;height=1080;hook_raw(1,v,4,0);HOST_CHECK(out[0]==241);n++;
 width=3840;height=2160;identify_glyph(0xdeadbeef);HOST_CHECK(!glyph_owner_transform.kind);n++;
 for(int i=0;i<10;i++){
   if(i==0)obj[0]=0;else if(i==1)obj[0x88/4]=0;else if(i==2)obj[0x8c/4]=8;else if(i==3)obj[0xac/4]=2;else if(i==4)obj[0xa4/4]=0x20;else if(i==5)obj[0x90/4]=2;else if(i==6)project.owner=0;else if(i==7)project.update_site=0;else if(i==8)project.flags=8;else anchor_offset_known=0;
   begin_owner_text(obj,width,height);HOST_CHECK(!owner_scope.kind);n++;
   obj[0]=0x8bf89c;obj[0x88/4]=0x8bf894;obj[0x8c/4]=0;obj[0xac/4]=1;obj[0xa4/4]=0;obj[0x90/4]=1;project.owner=(u32)(uintptr_t)obj;project.update_site=0x5c7253;project.flags=0;anchor_offset_known=1;
 }
 begin_owner_text(obj,1280,720);HOST_CHECK(!owner_scope.kind);n++;
 begin_owner_text(obj,1279,1200);HOST_CHECK(!owner_scope.kind);n++;
 g_draw_site=0x5c7346;hook_vertices(1,v,4,0);HOST_CHECK(out[0]==241);n++;
 g_draw_site=0x5c7345;project.flags=8;hook_vertices(1,v,4,0);HOST_CHECK(out[0]==241);n++;
 printf("%d ranking owner-scope queue, paired render and isolation cases PASS\n",n);n=0;
 /* The two list project update families share the exact old menu affine map.
    Exercise both with previously unrecognised producer addresses and all three sinks. */
 project.owner=(u32)(uintptr_t)obj;project.vtable=0x8b1234;project.flags=0;g_draw_flags=0;g_draw_site=0x5aeba5;
 for(int j=0;j<2;j++){
   project.update_site=j?0x5b3d7c:0x5bbc4f;
   for(int i=0;i<100;i++){
     HOST_CHECK(owner_list_scope(&project,project.owner,project.vtable,width,height,&menu_owner_scope));
     menu_scope_active=1;menu_scope_depth=1;owner_scope.kind=0;
     stack[0x13c/4]=0x500001;tag_glyph(stack,g);menu_scope_active=0;menu_scope_depth=0;menu_owner_scope.kind=0;identify_glyph(g[0x54/4]);
     HOST_CHECK(glyph_owner_transform.kind==8);hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-147)<.001f&&fabsf(out[1]-303)<.001f);
     hook_vertices(1,v,4,0);HOST_CHECK(fabsf(out[0]-147)<.001f&&fabsf(out[1]-303)<.001f&&out[3]==.25f);n++;
   }
   OwnerTransform t;HOST_CHECK(owner_list_scope(&project,project.owner,project.vtable,width,height,&t));
   u32 icon[12]={1100,77,floatbits(241),floatbits(209),floatbits(1),floatbits(2),floatbits(240),floatbits(208),floatbits(20),floatbits(21),99,12};
   u32 legacy_icon[12];memcpy(legacy_icon,icon,sizeof(icon));HOST_CHECK(map_owner_icon(icon,&t,width,height));HOST_CHECK(map_menu_icon(legacy_icon,width,height,1));HOST_CHECK(!memcmp(icon,legacy_icon,sizeof(icon)));n++;
   HOST_CHECK(!map_owner_icon(icon,&t,1920,1080));HOST_CHECK(!owner_list_scope(&project,project.owner+4,project.vtable,width,height,&t));HOST_CHECK(!owner_list_scope(&project,project.owner,project.vtable+4,width,height,&t));n+=3;
 }
 /* Snapshot survives the producer but not a change of resolution. */
 width=1920;height=1080;hook_raw(1,v,4,0);HOST_CHECK(out[0]==241);width=3840;height=2160;n++;
 menu_scope_depth=2;menu_scope_active=1;HOST_CHECK(owner_list_scope(&project,project.owner,project.vtable,width,height,&menu_owner_scope));tag_glyph(stack,g);identify_glyph(g[0x54/4]);HOST_CHECK(!glyph_owner_transform.kind);menu_scope_depth=menu_scope_active=0;n++;
 printf("%d list owner-scope, legacy equivalence, icon and isolation cases PASS\n",n);n=0;
 /* Item and equipment text must use the same transform as their panel,
    even for unrecognised, nested, or normally unscaled producers. */
 const u32 status_classes[]={0x8bdcfc,0x8bdb54,0x8bd52c,0x8bd9dc};
 const u32 status_returns[]={0x5b481b,0x5b4853,0x5b48a0,0x5b55d0,0x5b568e,0x5b5b5a,0x5b5bd7,0x5afd06,0x5afd37,0x5afd64,0x5afdee,0x5afe1f,0x5afe69,0x5afe92,0x500001};
 memset(obj,0,sizeof(obj));obj[0x90/4]=1;project.owner=(u32)(uintptr_t)obj;project.update_site=0x5b3d7c;project.flags=0;
 g_draw_site=0x5aeba5;g_draw_flags=0;
 const u32 status_dims[][2]={{1366,768},{1920,1080},{3840,2160},{1280,800},{1920,1200},{2560,1080},{3440,1440},{5120,1440},{7680,720},{1280,1280},{3840,2161}};
 for(unsigned d=0;d<COUNT(status_dims);d++){
 width=status_dims[d][0];height=status_dims[d][1];
 for(unsigned j=0;j<COUNT(status_classes);j++)for(unsigned pct=50;pct<=100;pct++)for(unsigned k=0;k<COUNT(status_returns);k++){
   obj[0]=project.vtable=status_classes[j];ui_scale_percent=pct;
   begin_status_text(obj,width,height);HOST_CHECK(owner_scope.kind==30);
   stack[0x13c/4]=k==COUNT(status_returns)-1?status_returns[k]:0x5672ef;stack[(0x13c+0x9c)/4]=status_returns[k];
   tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==30);
   hook_raw(1,v,4,0);float x=out[0],y=out[1];
   float dx=ui_display_anchor_fraction(width,height,1280,.075f),dy=ui_display_anchor_fraction(width,height,720,.075f);
   HOST_CHECK(fabsf(x-ui_display_axis_map(v[0],dx,width,height,1280))<.003f&&fabsf(y-ui_display_axis_map(v[1],dy,width,height,720))<.003f);
   hook_vertices(1,v,4,0);HOST_CHECK(fabsf(out[0]-x)<.003f&&fabsf(out[1]-y)<.003f&&out[3]==.25f);n++;
 }
 }
 width=3840;height=2160;
 ui_scale_percent=100;
 for(int j=0;j<8;j++){
   obj[0]=project.vtable=status_classes[0];obj[0x90/4]=1;project.owner=(u32)(uintptr_t)obj;project.flags=0;project.update_site=0x5b3d7c;anchor_offset_known=anchor_offset_active=1;
   if(j==0)obj[0]=0x8bd84c;else if(j==1)obj[0x90/4]=0;else if(j==2)project.owner++;else if(j==3)project.vtable++;else if(j==4)project.flags=4;else if(j==5)project.update_site=0x5bbc4f;else if(j==6)anchor_offset_known=0;else anchor_offset_active=0;
   begin_status_text(obj,width,height);HOST_CHECK(!owner_scope.kind);n++;
 }
 anchor_offset_known=anchor_offset_active=1;obj[0]=project.vtable=status_classes[0];project.owner=(u32)(uintptr_t)obj;project.flags=0;project.update_site=0x5b3d7c;
 begin_status_text(obj,1280,720);HOST_CHECK(!owner_scope.kind);begin_status_text(obj,1279,1200);HOST_CHECK(!owner_scope.kind);n+=2;
 begin_status_text(obj,width,height);tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);width=1920;height=1080;hook_raw(1,v,4,0);HOST_CHECK(out[0]==v[0]);width=3840;height=2160;n++;
 tag_glyph(stack,g);identify_glyph(g[0x54/4]);HOST_CHECK(!glyph_owner_transform.kind);n++;
 printf("%d item/equipment/ability/main-menu text-panel parity and scope guards PASS\n",n);n=0;
 /* Job panel, text, and every direct progress-bar layer share one map. */
 for(unsigned d=0;d<COUNT(status_dims);d++){
   width=status_dims[d][0];height=status_dims[d][1];
   for(unsigned pct=50;pct<=100;pct++){
     ui_scale_percent=pct;memset(compare_obj,0,sizeof compare_obj);
     compare_obj[0]=PSU_JOB_STATUS_VTABLE;compare_obj[0x88/4]=PSU_JOB_STATUS_WRAPPER;
     compare_obj[0x90/4]=1;compare_obj[0xac/4]=1;
     project=(Project){0};project.project=1;project.update_site=PSU_JOB_STATUS_UPDATE_RETURN;
     record_job_project(&project,compare_obj,1);HOST_CHECK(project.owner==(u32)(uintptr_t)compare_obj);
     begin_status_text(compare_obj,width,height);HOST_CHECK(owner_scope.kind==30);
     OwnerTransform t=owner_scope;
     stack[0x13c/4]=0x5672ef;stack[(0x13c+0x9c)/4]=PSU_VA_5B6FC4;
     tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==30);
     hook_raw(1,v,4,0);float expect[20];memcpy(expect,out,sizeof expect);
     g_draw_site=PSU_LIST_WINDOW_DRAW_SITE;hook_vertices(1,v,4,0);HOST_CHECK(!memcmp(expect,out,sizeof expect));
     float bar[12]={241,209,7,261,209,8,241,229,9,261,229,10};
     const u32 bars[]={PSU_VA_5759E3,PSU_VA_575A86,PSU_VA_575B26};
     owner_scope=t;format_value=1;
     for(unsigned k=0;k<COUNT(bars);k++){
       test_site=bars[k];job_status_graphics=0;hook_raw(1,bar,4,0);HOST_CHECK(!memcmp(out,bar,sizeof bar));
       job_status_graphics=1;hook_raw(1,bar,4,0);
       for(unsigned a=0;a<4;a++){HOST_CHECK(fabsf(out[a*3]-expect[a*5])<.004f&&fabsf(out[a*3+1]-expect[a*5+1])<.004f&&out[a*3+2]==bar[a*3+2]);}
       float dx,dy;HOST_CHECK(!job_bar_delta(bars[k],2,4,1,width,height,&dx,&dy));HOST_CHECK(!job_bar_delta(bars[k],1,3,1,width,height,&dx,&dy));HOST_CHECK(!job_bar_delta(bars[k],1,4,2,width,height,&dx,&dy));n++;
     }
     job_status_graphics=0;owner_scope.kind=0;format_value=2;test_site=PSU_FONT_DRAW_SITE_B;
   }
 }
 for(unsigned bad=0;bad<9;bad++){
   u32 before[COUNT(compare_obj)];memcpy(before,compare_obj,sizeof before);Project saved=project;
   project.owner=project.vtable=0;
   switch(bad){case 0:project.flags=4;break;case 1:project.logical=1;break;case 2:project.update_site=0;break;
    case 3:compare_obj[0]=0;break;case 4:compare_obj[0x88/4]=0;break;case 5:compare_obj[0x90/4]=2;break;
    case 6:compare_obj[0xac/4]=0;break;case 7:compare_obj[0xa4/4]=0x20;break;case 8:project.project=2;break;}
   record_job_project(&project,compare_obj,1);HOST_CHECK(!project.owner&&!project.vtable);
   begin_status_text(compare_obj,width,height);HOST_CHECK(!owner_scope.kind);
   memcpy(compare_obj,before,sizeof compare_obj);project=saved;n++;
 }
 printf("%d Job status panel, text, three bar layers and receipt rejection cases PASS\n",n);n=0;
 /* Comparison panel uses a native child position, not a guessed proximity.
    Test the exact capture and deferred glyph/CSD sinks under the parent's map. */
 for(unsigned d=0;d<COUNT(status_dims);d++){
   width=status_dims[d][0];height=status_dims[d][1];
   for(unsigned j=0;j<2;j++)for(unsigned pct=50;pct<=100;pct++){
     ui_scale_percent=pct;memset(compare_obj,0,sizeof compare_obj);memset(compare_parent,0,sizeof compare_parent);
     HOST_CHECK((uintptr_t)compare_obj<=UINT32_MAX&&(uintptr_t)compare_parent<=UINT32_MAX);
     compare_obj[0]=PSU_COMPARE_VTABLE;compare_obj[0x88/4]=PSU_COMPARE_WRAPPER_VTABLE;compare_obj[0x90/4]=1;compare_obj[0xac/4]=1;
     compare_obj[0x14/4]=(u32)(uintptr_t)compare_parent;compare_parent[0]=status_classes[j];compare_parent[0x90/4]=2;
     compare_parent[0xec/4]=(u32)(uintptr_t)compare_obj;
     float rx=(width-1280.f)*.075f,ry=(height-720.f)*.075f,x=rx+64,y=ry+32;
     compare_parent[0x38/4]=floatbits(x);compare_parent[0x3c/4]=floatbits(y);compare_parent[0x40/4]=floatbits(290);
     compare_obj[0x38/4]=floatbits(x+292);compare_obj[0x3c/4]=floatbits(y);
     project=(Project){0};project.project=1;project.update_site=PSU_COMPARE_UPDATE_RETURN;
     parent_project=(Project){0};parent_project.project=2;parent_project.update_site=PSU_VA_5B3D7C;
     parent_project.owner=(u32)(uintptr_t)compare_parent;parent_project.vtable=compare_parent[0];
     u32 child_before[COUNT(compare_obj)],parent_before[COUNT(compare_parent)];
     memcpy(child_before,compare_obj,sizeof compare_obj);memcpy(parent_before,compare_parent,sizeof compare_parent);
     record_compare_project(&project,compare_obj,1);HOST_CHECK(project.owner==(u32)(uintptr_t)compare_obj&&project.vtable==PSU_COMPARE_VTABLE);
     OwnerTransform t;HOST_CHECK(owner_list_transform(&parent_project,width,height,&t));
     begin_compare_text(compare_obj,width,height);HOST_CHECK(owner_scope.kind==30&&owner_scope.dx==t.dx&&owner_scope.dy==t.dy);
     stack[0x13c/4]=0x5672ef;stack[(0x13c+0x9c)/4]=PSU_VA_5B62C9;
     tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==30);
     float quad[20]={x+292,y,7,.25,.5,x+312,y,7,.75,.5,x+292,y+20,7,.25,1,x+312,y+20,7,.75,1};
     hook_raw(1,quad,4,0);float expected[20];memcpy(expected,out,sizeof expected);
     for(unsigned a=0;a<4;a++){float xx,yy;HOST_CHECK(owner_map_point(&t,width,height,quad[a*5],quad[a*5+1],&xx,&yy));HOST_CHECK(fabsf(out[a*5]-xx)<.004f&&fabsf(out[a*5+1]-yy)<.004f);HOST_CHECK(!memcmp(out+a*5+2,quad+a*5+2,12));}
     g_draw_site=PSU_GENERIC_WINDOW_DRAW_SITE;g_draw_flags=0;hook_vertices(1,quad,4,0);HOST_CHECK(!memcmp(expected,out,sizeof expected));
     /* Same affine map preserves exactly the scaled native 2-pixel gap. */
     float px,py;HOST_CHECK(owner_map_point(&t,width,height,x+290,y,&px,&py));HOST_CHECK(fabsf(out[0]-px-2*ui_display_axis_scale(width,height,1280))<.004f&&fabsf(out[1]-py)<.004f);
     HOST_CHECK(!memcmp(child_before,compare_obj,sizeof compare_obj)&&!memcmp(parent_before,compare_parent,sizeof compare_parent));
     ++n;
   }
 }
 /* Capture gates are fail-closed, and no parent pointer survives capture. */
 for(unsigned bad=0;bad<15;bad++){
   u32 child_before[COUNT(compare_obj)],parent_before[COUNT(compare_parent)];Project pbefore=parent_project,qbefore=project;
   memcpy(child_before,compare_obj,sizeof compare_obj);memcpy(parent_before,compare_parent,sizeof compare_parent);
   project.owner=project.vtable=0;
   switch(bad){case 0:project.flags=4;break;case 1:project.logical=1;break;case 2:project.update_site=0;break;case 3:compare_obj[0]=0;break;
    case 4:compare_obj[0x88/4]=0;break;case 5:compare_obj[0x90/4]=2;break;case 6:compare_obj[0xac/4]=0;break;
    case 7:compare_obj[0xa4/4]=0x20;break;case 8:compare_obj[0x14/4]=0;break;case 9:compare_parent[0]=0;break;
    case 10:compare_parent[0xec/4]=0;break;case 11:parent_project.owner=0;break;case 12:parent_project.update_site=0;break;
    case 13:compare_obj[0x38/4]=floatbits(42);break;case 14:compare_obj[0x3c/4]=0x7fc00000;break;}
   record_compare_project(&project,compare_obj,1);HOST_CHECK(!project.owner&&!project.vtable);begin_compare_text(compare_obj,width,height);HOST_CHECK(!owner_scope.kind);
   OwnerTransform t;HOST_CHECK(!owner_compare_transform(&project,width,height,&t));
   memcpy(compare_obj,child_before,sizeof compare_obj);memcpy(compare_parent,parent_before,sizeof compare_parent);parent_project=pbefore;project=qbefore;++n;
 }
 compare_obj[0x14/4]=0;begin_compare_text(compare_obj,width,height);HOST_CHECK(owner_scope.kind==30);owner_scope.kind=0;++n;
 printf("%d comparison child/parent attachment, deferred text-panel parity, gap and rejection cases PASS\n",n);n=0;
 width=3840;height=2160;ui_scale_percent=100;project=(Project){0};project.project=1;
 /* Creator: one owner virtual method covers both direct and nested text.
    No reliance on a recognized return address for the scoped glyph. */
 memset(obj,0,sizeof(obj));obj[0]=0x8bc838;obj[0x28/4]=1;creation_owner=(u32)(uintptr_t)obj;creation_live=1;
 project.update_site=0x5a93b8;project.flags=0x80000014;g_draw_flags=project.flags;g_draw_site=0x64dd20;
 v[0]=279;v[1]=380;v[5]=299;v[6]=380;v[10]=279;v[11]=400;v[15]=299;v[16]=400;
 for(int i=0;i<100;i++){
   begin_creator_text(obj,width,height);HOST_CHECK(owner_scope.kind==19);
   stack[0x13c/4]=0x500001;tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==19);
   hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-399)<.001f&&fabsf(out[1]-384)<.001f);hook_vertices(1,v,4,0);HOST_CHECK(fabsf(out[0]-399)<.001f&&fabsf(out[1]-384)<.001f&&out[3]==.25f);n++;
 }
 width=1920;height=1080;hook_raw(1,v,4,0);HOST_CHECK(out[0]==279);width=3840;height=2160;n++;
 tag_glyph(stack,g);identify_glyph(g[0x54/4]);HOST_CHECK(!glyph_owner_transform.kind);hook_raw(1,v,4,0);HOST_CHECK(out[0]==279);n++;
 obj[0]=0;begin_creator_text(obj,width,height);HOST_CHECK(!owner_scope.kind);obj[0]=0x8bc838;n++;
 obj[0x28/4]=0;begin_creator_text(obj,width,height);HOST_CHECK(!owner_scope.kind);obj[0x28/4]=1;n++;
 creation_live=0;begin_creator_text(obj,width,height);HOST_CHECK(!owner_scope.kind);hook_vertices(1,v,4,0);HOST_CHECK(out[0]==279);creation_live=1;n++;
 begin_creator_text(obj,1280,720);HOST_CHECK(!owner_scope.kind);n++;
 printf("%d creator owner-scope, paired render and isolation cases PASS\n",n);n=0;
 /* Recorded lobby panel anchor and first native panel bounds. Scope the
    glyph, panel and child cursor through the same bottom-right map. */
 memset(obj,0,sizeof(obj));obj[0]=0x8bbec4;obj[0x88/4]=0x8bbeb8;obj[0x90/4]=1;project.owner=(u32)(uintptr_t)obj;
 project.vtable=obj[0];project.flags=g_draw_flags=0;project.selectable=2;g_draw_site=0x5737b0;
 v[0]=3282;v[1]=1873;v[5]=3558;v[6]=1873;v[10]=3282;v[11]=1999;v[15]=3558;v[16]=1999;
 for(int i=0;i<100;i++){
   project.update_site=i%3==0?0x5736b6:i%3==1?0x573705:0x573736;
   begin_lobby_text(obj,width,height);HOST_CHECK(owner_scope.kind==24);
   stack[0x13c/4]=0x500001;tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==24);
   hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-2742)<.001f&&fabsf(out[1]-1623)<.001f);
   hook_vertices(1,v,4,0);HOST_CHECK(fabsf(out[0]-2742)<.001f&&fabsf(out[1]-1623)<.001f&&out[3]==.25f);n++;
   project.vtable=0x8b0000;project.update_site=0x574f13;g_draw_site=0x574f79;
   hook_vertices(1,v,4,0);HOST_CHECK(fabsf(out[0]-2742)<.001f&&fabsf(out[1]-1623)<.001f);n++;
   project.vtable=obj[0];g_draw_site=0x5737b0;
 }
 width=1920;height=1080;hook_raw(1,v,4,0);HOST_CHECK(out[0]==3282);width=3840;height=2160;n++;
 project.update_site=0x573705;begin_lobby_text(obj,width,height);HOST_CHECK(owner_scope.kind==24);
 u32 lobbyicon[12]={1100,77,floatbits(3282),floatbits(1873),floatbits(1),floatbits(2),floatbits(3282),floatbits(1873),floatbits(20),floatbits(21),99,12};
 HOST_CHECK(map_owner_icon(lobbyicon,&owner_scope,width,height));HOST_CHECK(lobbyicon[2]==floatbits(2742)&&lobbyicon[3]==floatbits(1623)&&lobbyicon[8]==floatbits(60));n++;
 owner_scope.kind=0;project.selectable=1;begin_lobby_text(obj,width,height);HOST_CHECK(!owner_scope.kind);hook_vertices(1,v,4,0);HOST_CHECK(out[0]==3282);n++;
 project.selectable=2;obj[0x88/4]=0;begin_lobby_text(obj,width,height);HOST_CHECK(!owner_scope.kind);obj[0x88/4]=0x8bbeb8;n++;
 project.owner++;begin_lobby_text(obj,width,height);HOST_CHECK(!owner_scope.kind);project.owner--;n++;
 begin_lobby_text(obj,1280,720);HOST_CHECK(!owner_scope.kind);n++;
 printf("%d lobby owner-scope glyph, panel, cursor, icon and isolation cases PASS\n",n);n=0;
 /* Test the actual new text pass policy and deferred glyphs for all six
    classes, including the lobby list extension rather than its graphics pass. */
 const u32 vts[]={0x8b769c,0x8b7f5c,0x8b85f4,0x8b8784,0x8bbd0c,0x8bbec4};
 memset(obj,0,sizeof(obj));obj[0x90/4]=1;obj[0xac/4]=1;obj[0x38/4]=floatbits(240);obj[0x3c/4]=floatbits(120);
 project.owner=(u32)(uintptr_t)obj;project.flags=0;project.update_site=0x573705;
 for(int j=0;j<6;j++){
   obj[0]=project.vtable=vts[j];project.selectable=j==5?2:1;obj[0x88/4]=j==5?0x8bbeb8:0;
   HOST_CHECK(selectable_text_method(vts[j])==(j==0||j==5?0x578d00:0x57dd10));n++;
   for(int i=0;i<50;i++){
     begin_selectable_text(obj,width,height);HOST_CHECK(owner_scope.kind==(j==5?24:25));
     stack[0x13c/4]=0x500001;tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);
     float ax=j==5?3282:240,ay=j==5?1873:120;
     v[0]=ax;v[1]=ay;v[5]=ax+10;v[6]=ay;v[10]=ax;v[11]=ay+10;v[15]=ax+10;v[16]=ay+10;
     hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-(j==5?2742:144))<.001f&&fabsf(out[1]-(j==5?1623:36))<.001f);n++;
   }
 }
 obj[0]=project.vtable=vts[1];project.selectable=1;
 begin_selectable_text(obj,width,height);HOST_CHECK(owner_scope.kind==25);
 float dx=0,dy=0;HOST_CHECK(resolve_selectable_glyph(&owner_scope,10,width,height,240,120,250,130,&dx,&dy)==10);n++;
 HOST_CHECK(resolve_selectable_glyph(&owner_scope,0,width,height,1000,1000,1010,1010,&dx,&dy)==0);n++;
 HOST_CHECK(resolve_selectable_glyph(&owner_scope,0,1920,1080,240,120,250,130,&dx,&dy)==0);n++;
 obj[0x38/4]=floatbits(1920);begin_selectable_text(obj,width,height);HOST_CHECK(!owner_scope.kind);n++;
 obj[0x38/4]=floatbits(240);obj[0xa4/4]=0x20;begin_selectable_text(obj,width,height);HOST_CHECK(!owner_scope.kind);n++;
 obj[0xa4/4]=0;project.owner=0;begin_selectable_text(obj,width,height);HOST_CHECK(!owner_scope.kind);n++;
 project.owner=(u32)(uintptr_t)obj;begin_selectable_text(obj,1280,720);HOST_CHECK(!owner_scope.kind);n++;
 obj[0]=0;begin_selectable_text(obj,width,height);HOST_CHECK(!owner_scope.kind&&!selectable_text_method(0));n++;
 printf("%d generic selectable text-pass scope checks PASS\n",n);n=0;
 /* Low-atlas icons: two owners and untagged HUD entries can share an ID.
    The geometry copy scales before clipping; native queue remains unchanged. */
 u32 records[255][12]={{0}}, original[12], result[12];IconBatch batch;
 OwnerTransform lobby;HOST_CHECK(safe_area_transform(&lobby,24,width,height,1));lobby.dx=width-1280-lobby.dx;lobby.dy=height-720-lobby.dy;
 test_site=0x5c19c5;raw_samples[ui_site_index(raw_sites,COUNT(raw_sites),test_site)]=raw_scaled_samples[ui_site_index(raw_sites,COUNT(raw_sites),test_site)]=255;
 for(int cycle=0;cycle<100;cycle++){
   clear_icon_tags();
   for(int k=0;k<5;k++){
     u32 r[12]={233+(cycle%48),77,floatbits(3282),floatbits(1873),floatbits(1),floatbits(2),floatbits(3282),floatbits(1873),floatbits(20),floatbits(21),99,12};
     if(k==3)r[0]=374;if(k==4)r[0]=1100;memcpy(records[k],r,sizeof(r));
   }
   begin_icon_batch(&batch,1,2,1,&lobby,width,height);HOST_CHECK(batch.t.kind==24);
   HOST_CHECK(end_icon_batch(&batch,1,2,5,&records[0][0],width,height)==3);
   for(int k=1;k<=3;k++){
     memcpy(original,records[k],sizeof(original));
     HOST_CHECK(consume_icon(1,2,5,k,records[k],result,width,height));
     HOST_CHECK(result[2]==floatbits(2742)&&result[3]==floatbits(1623)&&result[4]==floatbits(3)&&result[5]==floatbits(6)&&result[6]==floatbits(2742)&&result[7]==floatbits(1623)&&result[8]==floatbits(60)&&result[9]==floatbits(63));
     HOST_CHECK(result[0]==original[0]&&result[1]==77&&result[10]==99&&result[11]==12&&!memcmp(original,records[k],sizeof(original)));
     /* Simulate builder output after clipping, then exercise actual raw hook. */
     v[0]=2742;v[1]=1623;v[5]=2752;v[6]=1623;v[10]=2742;v[11]=1633;v[15]=2752;v[16]=1633;
     hook_raw(1,v,4,0);HOST_CHECK(out[0]==2742&&out[1]==1623&&out[3]==.25f&&!icon_low_owned);n++;
   }
   /* Same atlas ID already in the queue before scope retains legacy HUD mapping. */
   HOST_CHECK(!consume_icon(1,2,5,0,records[0],result,width,height));HOST_CHECK(!take_low_icon_owned());
   v[0]=241;v[1]=1500;v[5]=251;v[6]=1500;v[10]=241;v[11]=1510;v[15]=251;v[16]=1510;
   hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-147)<.001f&&fabsf(out[1]-504)<.001f);n++;
   HOST_CHECK(!consume_icon(1,2,5,4,records[4],result,width,height)&&!take_low_icon_owned());n++;
 }
 /* Queue reset/identity/epoch guards and invalidation when a slot is reused. */
 clear_icon_tags();begin_icon_batch(&batch,1,2,0,&lobby,width,height);
 HOST_CHECK(end_icon_batch(&batch,1,2,1,&records[0][0],width,height)==1);
 HOST_CHECK(!consume_icon(1,2,1,0,records[0],result,1920,1080)&&take_low_icon_owned());n++;
 begin_icon_batch(&batch,1,2,0,&lobby,width,height);HOST_CHECK(end_icon_batch(&batch,1,2,1,&records[0][0],width,height)==1);
 records[0][1]++;HOST_CHECK(!consume_icon(1,2,1,0,records[0],result,width,height)&&!take_low_icon_owned());records[0][1]--;n++;
 begin_icon_batch(&batch,1,2,0,&lobby,width,height);clear_icon_tags();HOST_CHECK(!end_icon_batch(&batch,1,2,1,&records[0][0],width,height));n++;
 begin_icon_batch(&batch,1,2,0,&lobby,width,height);HOST_CHECK(!end_icon_batch(&batch,1,3,1,&records[0][0],width,height));n++;
 begin_icon_batch(&batch,1,2,255,&lobby,width,height);HOST_CHECK(!batch.t.kind);n++;
 begin_icon_batch(&batch,1,2,0,&lobby,1280,720);HOST_CHECK(!batch.t.kind);n++;
 begin_icon_batch(&batch,1,2,254,&lobby,width,height);memcpy(records[254],records[0],sizeof(original));HOST_CHECK(end_icon_batch(&batch,1,2,255,&records[0][0],width,height)==1);
 HOST_CHECK(consume_icon(1,2,255,254,records[254],result,width,height)&&take_low_icon_owned());HOST_CHECK(!consume_icon(1,2,255,254,records[254],result,width,height));n++;
 begin_icon_batch(&batch,1,2,0,&lobby,width,height);records[0][4]=0x7fc00000;HOST_CHECK(end_icon_batch(&batch,1,2,1,&records[0][0],width,height)==1);HOST_CHECK(!consume_icon(1,2,1,0,records[0],result,width,height)&&take_low_icon_owned());n++;
 clear_icon_tags();HOST_CHECK(!consume_icon(1,2,1,0,records[0],result,width,height));n++;
 printf("%d deferred low-atlas icon checks PASS\n",n);
 n=0;owner_scope.kind=0;menu_scope_depth=0;menu_scope_active=0;test_site=0x4b75e5;width=3840;height=2160;
 bubble_valid=1;bubble_x=600;bubble_y=500;move_valid=1;move_x=700;move_y=600;
 memset(stack,0,sizeof stack);memset(g,0,sizeof g);stack[0]=0x4b8753;
 for(int i=0;i<100;i++){
   int moving=i&1;stack[0x13c/4]=moving?0x4b7a94:0x5672ef;
   stack[(0x13c+0x5c)/4]=moving?0x50ba98:0;stack[(0x13c+0x9c)/4]=moving?0:0x584e35;
   g[0x54/4]=0x600000+i*60;tag_glyph(stack,g);identify_glyph(g[0x54/4]);
   HOST_CHECK(glyph_owner_transform.kind==(moving?15:11));HOST_CHECK(glyph_owner_transform.w==3840);
   hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-(v[0]-(moving?700:600)*2.0f/3)*3)<.001f);
   width=1920;height=1080;hook_raw(1,v,4,0);HOST_CHECK(out[0]==v[0]);width=3840;height=2160;n++;
 }
 /* Explicit live owner takes priority over a recovered anchor, and reused
    slots do not retain old owner metadata. */
 physical_anchor_transform(&owner_scope,19,width,height,219,378);tag_glyph(stack,g);identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==19);n++;
 owner_scope.kind=0;stack[0x13c/4]=0x400123;tag_glyph(stack,g);identify_glyph(g[0x54/4]);HOST_CHECK(!glyph_owner_transform.kind);n++;
 printf("%d legacy anchor snapshot and resolution checks PASS\n",n);n=0;
 /* Reproduce a message straddling 40% X. Previously the left glyphs
    stayed tiny while the right glyphs moved away. Same affine for all. */
 bubble_valid=move_valid=0;memset(obj,0,sizeof obj);memset(stack,0,sizeof stack);
 stack[0]=0x4b8753;stack[0x13c/4]=0x5672ef;stack[(0x13c+0x9c)/4]=0x57bda5;
 project.flags=g_draw_flags=0;g_draw_site=0x5737b0;g_draw_project=1;project.update_site=0x573705;
 for(int c=0;c<COUNT(message_classes);c++)for(int i=0;i<100;i++){
   obj[0]=project.vtable=message_classes[c];obj[0x90/4]=1;
   obj[0x38/4]=floatbits(1284);obj[0x3c/4]=floatbits(910);obj[0x40/4]=floatbits(440);obj[0x44/4]=floatbits(130);
   begin_message_scope(obj,width,height);HOST_CHECK(owner_scope.kind==26&&message_scope_project==1);
   OwnerTransform snap=owner_scope;float expected_x,expected_y,ax,ay;HOST_CHECK(message_anchor(obj,width,height,&ax,&ay)==4);
   HOST_CHECK(ax==1504&&ay==975);
   /* draw on both sides of the previous threshold; output position and size
      of each glyph and matching panel quad must be identical */
   float x=1290+i*4.2f,y=920+i%5;v[0]=v[10]=x;v[5]=v[15]=x+12;v[1]=v[6]=y;v[11]=v[16]=y+16;
   g[0x54/4]=0x700000+i*60;tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);
   HOST_CHECK(glyph_owner_transform.kind==26);HOST_CHECK(owner_map_point(&snap,width,height,x,y,&expected_x,&expected_y));
   hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-expected_x)<.002f&&fabsf(out[1]-expected_y)<.002f&&fabsf(out[5]-out[0]-36)<.002f);
   begin_message_scope(obj,width,height);hook_vertices(1,v,4,0);HOST_CHECK(fabsf(out[0]-expected_x)<.002f&&fabsf(out[1]-expected_y)<.002f);n++;
 }
 /* preserve old central mapping, reject invalid/foreign owner and stale queue */
 obj[0]=project.vtable=0x8b78d4;obj[0x38/4]=floatbits(1790);obj[0x3c/4]=floatbits(1060);obj[0x40/4]=floatbits(260);obj[0x44/4]=floatbits(40);
 begin_message_scope(obj,width,height);HOST_CHECK(owner_scope.kind==26&&owner_scope.dx==1280&&owner_scope.dy==720);n++;
 tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);width=1920;height=1080;hook_raw(1,v,4,0);HOST_CHECK(out[0]==v[0]);n++;
 width=3840;height=2160;obj[0x8c/4]=8;begin_message_scope(obj,width,height);HOST_CHECK(!owner_scope.kind);n++;
 obj[0x8c/4]=0;obj[0]=0;begin_message_scope(obj,width,height);HOST_CHECK(!owner_scope.kind);n++;
 obj[0]=0x8b78d4;begin_message_scope(obj,1280,720);HOST_CHECK(!owner_scope.kind);n++;
 begin_message_scope(obj,width,height);g_draw_project=2;hook_vertices(1,v,4,0);HOST_CHECK(out[0]==v[0]);n++;
 printf("%d whole-message owner and boundary regression checks PASS\n",n);n=0;
 /* Actual line owner and deferred icon mapping. The bar already spans
    the physical display horizontally; only its vertical metrics scale. */
 memset(obj,0,sizeof obj);obj[0]=0x8b6d7c;obj[0x38/4]=floatbits(0);obj[0x3c/4]=floatbits(1120);obj[0x40/4]=floatbits(3840);
 for(int i=0;i<100;i++){
   begin_line_scope(obj,width,height);HOST_CHECK(owner_scope.kind==27);OwnerTransform snap=owner_scope;
   stack[(0x13c+0x9c)/4]=0x56738b;g[0x54/4]=0x800000+i*60;
   tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==27);
   float x=1800+i,y=1144,ex,ey;v[0]=v[10]=x;v[5]=v[15]=x+12;v[1]=v[6]=y;v[11]=v[16]=y+17;
   HOST_CHECK(owner_map_point(&snap,width,height,x,y,&ex,&ey));hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-ex)<.003f&&fabsf(out[1]-ey)<.003f);
   clear_icon_tags();memset(records,0,2*sizeof records[0]);records[0][0]=200;records[0][2]=floatbits(0);records[0][3]=floatbits(1134);records[0][4]=floatbits(7.5f);records[0][5]=floatbits(1);records[0][8]=records[0][9]=floatbits(9999);
   records[1][0]=233;begin_icon_batch(&batch,1,2,0,&snap,width,height);HOST_CHECK(end_icon_batch(&batch,1,2,2,&records[0][0],width,height)==1);
   HOST_CHECK(consume_icon(1,2,2,0,records[0],result,width,height));HOST_CHECK(result[2]==records[0][2]&&result[4]==records[0][4]&&result[8]==records[0][8]&&result[9]==records[0][9]);
   HOST_CHECK(fabsf(((union {u32 u;float f;}){.u=result[3]}).f-1162)<.003f&&result[5]==floatbits(3));HOST_CHECK(take_low_icon_owned());HOST_CHECK(!consume_icon(1,2,2,1,records[1],result,width,height));n++;
 }
 begin_line_scope(obj,1280,720);HOST_CHECK(!owner_scope.kind);n++;obj[0]=0x8b6bbc;begin_line_scope(obj,width,height);HOST_CHECK(owner_scope.kind==27);n++;
 /* Timer in the right anchored TWindowTitle family. */
 owner_scope.kind=0;glyph_owner_transform.kind=0;glyph_origin=0x5672ef;glyph_outer=0x5820e7;glyph_menu=0;glyph_bubble=0;
 v[0]=v[10]=3440;v[5]=v[15]=3452;v[1]=v[6]=300;v[11]=v[16]=317;
 hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-3216)<.003f&&fabsf(out[1]-576)<.003f);n++;
 printf("%d announcement and timer regression checks PASS\n",n);n=0;
 /* Reproduce exact 4K map panel and both raw depth quads after logging stops. */
 memset(obj,0,sizeof obj);obj[0]=project.vtable=0x8b78d4;obj[0x90/4]=1;obj[0xac/4]=1;
 obj[0x38/4]=floatbits(288);obj[0x3c/4]=floatbits(195);obj[0x40/4]=floatbits(542);obj[0x44/4]=floatbits(236);
 g_draw_site=0x5737b0;g_draw_project=1;project.flags=g_draw_flags=0;project.update_site=0x573705;
 HOST_CHECK(large_map_rect(width,height,1,288,195,542,236,&dx,&dy));
 for(int i=0;i<100;i++){
   begin_message_scope(obj,width,height);HOST_CHECK(owner_scope.kind==26&&fabsf(owner_scope.dx-192)<.001f&&fabsf(owner_scope.dy-108)<.001f);
   float panel[20]={288,195,7,.25,.5,830,195,7,.75,.5,288,431,7,.25,1,830,431,7,.75,1};
   hook_vertices(1,panel,4,0);HOST_CHECK(fabsf(out[0]-288)<.002f&&fabsf(out[1]-261)<.002f&&fabsf(out[5]-1914)<.002f);
   format_value=1;float mask[12]={288,195,7,830,195,7,288,431,7,830,431,7};
   test_site=i%2?0x586acd:0x5d3d51;hook_raw(1,mask,4,0);HOST_CHECK(fabsf(out[0]-288)<.002f&&fabsf(out[1]-261)<.002f&&fabsf(out[3]-1914)<.002f);
   format_value=2;n++;
 }
 HOST_CHECK(!large_map_rect(width,height,1,288,195,542,230,&dx,&dy));n++;
 HOST_CHECK(!large_map_rect(1280,720,1,96,87,542,236,&dx,&dy));n++;
 obj[0]=project.vtable=0x8b85f4;obj[0x88/4]=0x8b85e8;obj[0xac/4]=0;obj[0xa4/4]=0x18;obj[0x38/4]=floatbits(1308);obj[0x3c/4]=floatbits(1282);obj[0x40/4]=floatbits(228);obj[0x44/4]=floatbits(84);
 for(int i=0;i<100;i++){
   test_site=0x4b75e5;begin_selectable_text(obj,width,height);HOST_CHECK(owner_scope.kind==28);OwnerTransform t=owner_scope;
   message_scope_project=1;float panel[20]={1308,1282,7,.25,.5,1536,1282,7,.75,.5,1308,1366,7,.25,1,1536,1366,7,.75,1};
   hook_vertices(1,panel,4,0);float px=out[0],py=out[1];HOST_CHECK(fabsf(px-1308)<.002f&&fabsf(py-1282)<.002f&&fabsf(out[5]-1992)<.002f&&fabsf(out[11]-1534)<.002f);
   g[0x54/4]=0x900000+i*60;tag_glyph(stack,g);owner_scope.kind=0;identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==28);
   hook_raw(1,panel,4,0);HOST_CHECK(fabsf(out[0]-px)<.002f&&fabsf(out[1]-py)<.002f);n++;
 }
 /* The child cursor is rendered after the choice's text scope ends.
    Exercise the actual capture and draw hooks with different owner/project
    identities, including refresh, stale resolution and 75% scaling. */
 u32 cursor[0xc0/4]={0};cursor[0]=0x8b733c;cursor[0x90/4]=1;
 project.owner=(u32)(uintptr_t)cursor;project.project=1;project.vtable=cursor[0];project.update_site=0x574f13;project.flags=0;
 g_draw_site=0x574f79;g_draw_project=1;g_draw_flags=0;
 float cv[20]={1400,1310,7,.25,.5,1420,1310,7,.75,.5,1400,1328,7,.25,1,1420,1328,7,.75,1};
 const u32 resolutions[][2]={{1600,900},{1920,1080},{2560,1440},{3840,2160},{7680,4320}};
 for(unsigned res=0;res<COUNT(resolutions);res++)for(unsigned pct=50;pct<=100;pct++){
   width=resolutions[res][0];height=resolutions[res][1];obj[0x38/4]=floatbits(width*.34f);obj[0x3c/4]=floatbits(height*.45f);
   ui_scale_percent=pct;begin_selectable_text(obj,width,height);HOST_CHECK(owner_scope.kind==28);OwnerTransform t=owner_scope;
   /* Use the actual panel, text and independent cursor sinks with the
      same script origin. Check physical position and scaled extent directly. */
   float ax=width*.34f,ay=height*.45f,k=ui_scale_factor(),xx,yy,ux,uy;
   HOST_CHECK(owner_map_point(&t,width,height,ax,ay,&xx,&yy));HOST_CHECK(fabsf(xx-ax)<.003f&&fabsf(yy-ay)<.003f);
   HOST_CHECK(owner_map_point(&t,width,height,ax+228,ay+84,&xx,&yy));HOST_CHECK(fabsf(xx-(ax+228*width/1280.0f*k))<.004f&&fabsf(yy-(ay+84*height/720.0f*k))<.004f);
   HOST_CHECK(owner_unmap_point(&t,width,height,xx,yy,&ux,&uy));HOST_CHECK(fabsf(ux-(ax+228))<.003f&&fabsf(uy-(ay+84))<.003f);n+=6;
   choice_text_cursor=(u32)(uintptr_t)cursor;capture_choice_cursor(&project,cursor,width,height);
   choice_text_cursor=0;owner_scope.kind=0;
   hook_vertices(1,cv,4,0);HOST_CHECK(fabsf(out[0]-ui_axis_map(cv[0],t.dx,width,1280))<.002f&&fabsf(out[1]-ui_axis_map(cv[1],t.dy,height,720))<.002f&&out[2]==7&&out[3]==.25f);n++;
   HOST_CHECK(choice_cursor_delta(&project,g_draw_site,0,width,height,&dx,&dy)==28);
   HOST_CHECK(!choice_cursor_delta(&project,g_draw_site,0,width+16,height+9,&dx,&dy));
   HOST_CHECK(!choice_cursor_delta(&project,0x5737b0,0,width,height,&dx,&dy));
   HOST_CHECK(!choice_cursor_delta(&project,g_draw_site,4,width,height,&dx,&dy));n+=4;
   /* An unscoped update of the same project invalidates old ownership. */
   capture_choice_cursor(&project,cursor,width,height);HOST_CHECK(!project.choice_w);hook_vertices(1,cv,4,0);HOST_CHECK(out[0]==cv[0]&&out[1]==cv[1]);n++;
 }
 width=3840;height=2160;ui_scale_percent=100;
 for(int j=0;j<10;j++){
   begin_selectable_text(obj,width,height);choice_text_cursor=(u32)(uintptr_t)cursor;
   project.owner=(u32)(uintptr_t)cursor;project.project=1;project.vtable=cursor[0]=0x8b733c;project.flags=0;project.update_site=0x574f13;cursor[0x90/4]=1;
   if(j==0)choice_text_cursor=0;else if(j==1)project.owner++;else if(j==2)project.vtable++;else if(j==3)cursor[0]++;else if(j==4)project.flags=4;else if(j==5)project.update_site++;else if(j==6)cursor[0x90/4]=0;else if(j==7)owner_scope.kind=0;else if(j==8)cursor[0x90/4]=2;else project.project=0;
   capture_choice_cursor(&project,cursor,width,height);HOST_CHECK(!project.choice_w);n++;
 }
 /* Preserve the previous centre policy for unknown CSD subobjects.
    Known Sirent selectors keep their origin or fit the overflowing axis. */
 OwnerTransform at;float mx,my;
 obj[0x38/4]=floatbits(1308);obj[0x3c/4]=floatbits(1282);obj[0x88/4]=0;
 HOST_CHECK(choice_transform(obj,width,height,&at));HOST_CHECK(owner_map_point(&at,width,height,1422,1324,&mx,&my));HOST_CHECK(fabsf(mx-1422)<.003f&&fabsf(my-1324)<.003f);n+=3;
 obj[0x88/4]=0x8b85e8;obj[0x38/4]=floatbits(3420);
 HOST_CHECK(choice_transform(obj,width,height,&at));HOST_CHECK(owner_map_point(&at,width,height,3420,1282,&mx,&my));HOST_CHECK(fabsf(mx-3156)<.003f&&fabsf(my-1282)<.003f);n+=3;
 HOST_CHECK(owner_map_point(&at,width,height,3648,1366,&mx,&my));HOST_CHECK(fabsf(mx-3840)<.004f&&fabsf(my-1534)<.004f);n+=2;
 obj[0x38/4]=floatbits(1308);HOST_CHECK(!choice_transform(obj,1280,720,&at));HOST_CHECK(!choice_transform(obj,1279,1200,&at));n+=2;
 choice_text_cursor=0;owner_scope.kind=0;project.flags=0;project.owner=(u32)(uintptr_t)obj;project.vtable=obj[0];g_draw_site=0x5737b0;
 printf("%d combined map, choice, and independent cursor scope checks PASS\n",n);n=0;
 for(int i=1;i<=64;i++){HOST_CHECK(combat_number_scale(3840,2160,(float)i)==3*i);HOST_CHECK(combat_number_scale(1280,720,(float)i)==i);n+=2;}
 HOST_CHECK(combat_number_scale(3840,2160,0)==0&&combat_number_scale(1280,1600,2)==2);n+=2;
 printf("%d large-map panel/mask, choice and number scale checks PASS\n",n);n=0;
 /* Replay the verified CP/palette domains via the actual hooks. The sample
    budget is exhausted, so the result cannot depend on diagnostics. */
 owner_scope.kind=0;glyph_owner_transform.kind=0;glyph_menu=glyph_bubble=0;
 glyph_origin=0x5672ef;g_draw_project=1;format_value=2;
 const u32 families[3][3]={{0x493707,0x56bc3e,0x00100005},{0x570261,0x57019c,0x00100004},{0x493707,0x5701b0,0x00100004}};
 const u32 cpfont[]={0x570941,0x570a11,0x570a95};
 float quad[20]={3459,1812,7,.25,.5,3503,1812,7,.75,.5,3459,1820,7,.25,1,3503,1820,7,.75,1};
 for(int i=0;i<100;i++){
   g_draw_site=families[i%3][0];project.update_site=families[i%3][1];g_draw_flags=project.flags=families[i%3][2];
   u32 before=allocations;hook_vertices(1,quad,4,0);HOST_CHECK(out[0]==3273&&out[1]==1440&&out[5]==3405&&out[2]==7&&out[3]==.25f&&allocations==before);n++;
   glyph_outer=cpfont[i%3];test_site=0x4b75e5;hook_raw(1,quad,4,0);HOST_CHECK(out[0]==3273&&out[1]==1440&&out[5]==3405&&allocations==before);n++;
 }
 project.flags=g_draw_flags=0x18;hook_vertices(1,quad,4,0);HOST_CHECK(out[0]==quad[0]);n++;
 glyph_outer=0x570940;hook_raw(1,quad,4,0);HOST_CHECK(out[0]==quad[0]);n++;
 glyph_outer=0x570941;float clipped[20];memcpy(clipped,quad,sizeof clipped);clipped[5]=3841;hook_raw(1,clipped,4,0);HOST_CHECK(out[0]==3273&&out[5]==4419);n++;
 glyph_outer=0x570941;anchor_offset_active=0;hook_raw(1,quad,4,0);HOST_CHECK(out[0]==quad[0]);n++;anchor_offset_active=1;
 /* Stack-copy boundary and heap fallback, for both actual hooks. */
 g_draw_site=0x570261;project.update_site=0x57019c;g_draw_flags=project.flags=0x00100004;
 float batch_geometry[45];for(int i=0;i<9;i++)memcpy(batch_geometry+i*5,quad+(i%4)*5,5*sizeof(float));
 for(int k=0;k<2;k++){
   void (*draw)(u32,const void*,u32,float)=k?hook_vertices:hook_raw;
   u32 a=allocations,b=frees;draw(1,batch_geometry,8,0);HOST_CHECK(allocations==a&&frees==b&&out[0]==3273);n++;
   draw(1,batch_geometry,9,0);HOST_CHECK(allocations==a+1&&frees==b+1&&out[40]==3273&&out[43]==.25f);n++;
   fail_alloc=1;draw(1,batch_geometry,9,0);HOST_CHECK(allocations==a+2&&frees==b+1&&out[0]==quad[0]);n++;fail_alloc=0;
   HOST_CHECK(batch_geometry[0]==quad[0]&&batch_geometry[40]==quad[0]);n++;
 }
 /* Diagnostics must not affect the paired geometry, source storage or
    native submission when the budget is fresh versus exhausted. */
 for(u32 pct=50;pct<=100;pct++){
   ui_scale_percent=pct;
   for(u32 k=0;k<3;k++){
     g_draw_site=families[k][0];project.update_site=families[k][1];g_draw_flags=project.flags=families[k][2];
     float traced[20],original[20];memcpy(original,quad,sizeof quad);
     u32 calls=sample_calls;
     sample_enabled=1;hook_vertices(1,quad,4,0);memcpy(traced,out,sizeof traced);
     sample_enabled=0;hook_vertices(1,quad,4,0);
     HOST_CHECK(sample_calls==calls+2&&!memcmp(traced,out,sizeof traced)&&!memcmp(original,quad,sizeof original));n++;
     /* Unsupported primitive must not reserve diagnostic capacity. */
     calls=sample_calls;hook_vertices(0,quad,4,0);HOST_CHECK(sample_calls==calls&&!memcmp(out,quad,sizeof original));n++;
   }
 }
 ui_scale_percent=100;
 printf("%d palette/CP, stack/heap and diagnostic independence checks PASS\n",n);n=0;
 /* Non-default scale on the actual paired HUD draw paths. Recovered anchor
    (3552,1998) must remain fixed; local glyph and panel dimensions shrink. */
 for(unsigned pct=50;pct<=100;pct+=5){
   ui_scale_percent=pct;float factor=pct/100.f;
   hook_vertices(1,quad,4,0);float expected_x=3552+(3273-3552)*factor,expected_y=1998+(1440-1998)*factor;
   HOST_CHECK(fabsf(out[0]-expected_x)<.003f&&fabsf(out[1]-expected_y)<.003f&&fabsf(out[5]-out[0]-132*factor)<.003f);
   hook_raw(1,quad,4,0);HOST_CHECK(fabsf(out[0]-expected_x)<.003f&&fabsf(out[1]-expected_y)<.003f);n++;
   OwnerTransform t;HOST_CHECK(make_owner_transform(&t,24,width,height,2368,1332));
   u32 item[12]={1234,0,floatbits(3459),floatbits(1812),floatbits(1),floatbits(1),floatbits(3459),floatbits(1812),floatbits(44),floatbits(8)};
   HOST_CHECK(map_owner_icon(item,&t,width,height));HOST_CHECK(fabsf(((union{u32 u;float f;}){.u=item[2]}).f-expected_x)<.003f&&fabsf(((union{u32 u;float f;}){.u=item[8]}).f-132*factor)<.003f);n++;
   HOST_CHECK(fabsf(combat_number_scale(width,height,2)-6*factor)<.0001f);n++;
 }
 printf("%d adjustable HUD, icon and combat number checks PASS\n",n);n=0;
 /* Subtitle glyphs retain the exact native measured centre and baseline.
    Exercise enqueue and both real raw sinks, including recursive layout. */
 u32 substack[256]={0};owner_scope.kind=menu_owner_scope.kind=menu_scope_depth=menu_scope_active=0;
 const u32 subres[][2]={{1281,721},{1366,768},{1601,901},{1600,900},{1920,1080},{2560,1440},{3841,2161},{3840,2160},{7680,4320}};
 for(u32 ri=0;ri<COUNT(subres);ri++)for(u32 pct=50;pct<=100;pct++)for(u32 nested=0;nested<2;nested++){
   width=subres[ri][0];height=subres[ri][1];ui_scale_percent=pct;
   float cx=width*.5f,cy=height*.54f,m=240,half=120,scale=width/1280.f*pct/100.f,scale_y=height/720.f*pct/100.f;
   memset(substack,0,sizeof substack);substack[0]=0x4b8753;substack[0x13c/4]=nested?0x4b8468:0x5672ef;
   u32 off=0x13c+(nested?0x140:0);substack[off/4]=0x5672ef;u32 *parent=substack+(off+0x9c)/4;
   parent[0]=0x557209;parent[0x18/4]=floatbits(m);parent[0x20/4]=floatbits(cx);parent[0x24/4]=floatbits(cy);parent[0x28/4]=floatbits(cx-half);parent[0x2c/4]=floatbits(cy);
   tag_glyph(substack,g);identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==31);n++;
   float sv[20]={cx-half,cy,7,.25f,.5f,cx+half,cy,7,.75f,.5f,cx-half,cy+17,7,.25f,1,cx+half,cy+17,7,.75f,1};
   for(int sink=0;sink<2;sink++){
     test_site=sink?0x4b73da:0x4b75e5;hook_raw(1,sv,4,0);
     HOST_CHECK(fabsf(out[0]-(cx-half*scale))<.004f&&fabsf(out[5]-(cx+half*scale))<.004f&&fabsf(out[1]-cy)<.004f&&fabsf(out[11]-(cy+17*scale_y))<.004f&&out[2]==7&&out[3]==.25f);n++;
   }
   /* The old CSD project (physical canvas, flags 0x18) remains untouched. */
   g_draw_site=0x557298;project.update_site=0x55703f;g_draw_flags=project.flags=0x18;hook_vertices(1,sv,4,0);HOST_CHECK(!memcmp(out,sv,sizeof sv));n++;
   /* Stale glyph transform cannot be consumed at another resolution. */
   width+=16;height+=9;test_site=0x4b75e5;hook_raw(1,sv,4,0);HOST_CHECK(!memcmp(out,sv,sizeof sv));n++;
   width-=16;height-=9;
   /* Unrelated producer reusing same glyph pool slot. */
   parent[0]=0x500001;tag_glyph(substack,g);identify_glyph(g[0x54/4]);HOST_CHECK(!glyph_owner_transform.kind);n++;
 }
 width=3840;height=2160;ui_scale_percent=75;
 for(int bad=0;bad<12;bad++){
   memset(substack,0,sizeof substack);substack[0]=0x4b8753;substack[0x13c/4]=0x5672ef;
   u32 *p=substack+(0x13c+0x9c)/4;p[0]=0x557209;p[0x18/4]=floatbits(240);p[0x20/4]=floatbits(1920);p[0x24/4]=floatbits(1166);p[0x28/4]=floatbits(1800);p[0x2c/4]=floatbits(1166);
   if(bad==0)p[0]++;else if(bad==1)p[0x20/4]=0x7fc00000;else if(bad==2)p[0x24/4]=0x7f800000;else if(bad==3)p[0x18/4]=0;else if(bad==4)p[0x18/4]=0x7fc00000;else if(bad==5)p[0x28/4]=floatbits(1700);else if(bad==6)p[0x2c/4]=floatbits(1167);else if(bad==7){p[0x20/4]=floatbits(130);p[0x28/4]=floatbits(10);}else if(bad==8){width=1280;height=720;}else if(bad==9){width=1279;height=1200;}else if(bad==10)ui_scale_percent=49;else substack[0x13c/4]=0x5672ee;
   tag_glyph(substack,g);identify_glyph(g[0x54/4]);HOST_CHECK(!glyph_owner_transform.kind);n++;width=3840;height=2160;ui_scale_percent=75;
 }
 printf("%d subtitle deferred text, centre, CSD isolation and guard checks PASS\n",n);n=0;
 /* Result text is in physical coordinates; preserve measured string alignment. */
 const u32 result_cases[][5]={{0x5c502f,0,8,0,0},{0x5c50f8,0,8,0x7c,1},{0x5c51eb,0,8,0x7c,1},
 {0x5672ef,0x5c7871,0x30,0x14,1},{0x5672ef,0x5c799b,0x30,0x14,1},{0x5672ef,0x5c7ac5,0x30,0x14,1},{0x5672ef,0x5c7bef,0x30,0x14,1},
 {0x5672ef,0x5c863a,0x30,0x14,1},{0x5672ef,0x5c8764,0x30,0x14,1},{0x5672ef,0x5c7e71,0x30,0x1c,1},{0x5672ef,0x5c7f9b,0x30,0x1c,1},
 {0x5672ef,0x5c7ebe,0x38,0x24,1},{0x5672ef,0x5c78be,0x38,0x1c,1},{0x5672ef,0x5c79e8,0x38,0x1c,1},{0x5672ef,0x5c7b12,0x38,0x1c,1},{0x5672ef,0x5c8687,0x38,0x1c,1},
 {0x5672ef,0x5c7c28,0x30,0,0},{0x5672ef,0x5c7fd4,0x30,0,0},{0x5672ef,0x5c878b,0x30,0,0},{0x5672ef,0x5c88ad,0x30,0x14,2}};
 const u32 result_res[][2]={{1280,720},{1920,1080},{3840,2160}};
 bubble_valid=move_valid=0;owner_scope.kind=menu_owner_scope.kind=menu_scope_depth=menu_scope_active=0;
 for(u32 ri=0;ri<COUNT(result_res);ri++)for(u32 pct=50;pct<=100;pct+=25)for(u32 k=0;k<COUNT(result_cases);k++){
   width=result_res[ri][0];height=result_res[ri][1];ui_scale_percent=pct;
   const u32 *c=result_cases[k];float left=width*.4f,y=height*.3f,m=120,pivot=left+(c[4]==2?m*.5f:c[4]?m:0);
   memset(substack,0,sizeof substack);substack[0]=0x4b8753;substack[0x13c/4]=c[0];
   u32 *p=substack+(0x13c+(c[1]?0x9c:0))/4;p[0]=c[1]?c[1]:c[0];p[c[2]/4]=floatbits(left);p[c[2]/4+1]=floatbits(y);if(c[3])p[c[3]/4]=floatbits(m);
   tag_glyph(substack,g);identify_glyph(g[0x54/4]);HOST_CHECK(glyph_owner_transform.kind==(ri?32:0));
   float v[20]={left,y,7,.25f,.5f,left+m,y,7,.75f,.5f,left,y+17,7,.25f,1,left+m,y+17,7,.75f,1};
   float factor=ri?width/1280.f*pct/100.f:1;
   for(int sink=0;sink<2;sink++){
     test_site=sink?0x4b73da:0x4b75e5;hook_raw(1,v,4,0);
     HOST_CHECK(fabsf(out[0]-(pivot+(left-pivot)*factor))<.004f&&fabsf(out[5]-(pivot+(left+m-pivot)*factor))<.004f&&fabsf(out[1]-y)<.004f&&fabsf(out[11]-(y+17*factor))<.004f&&out[2]==7&&out[3]==.25f);n++;
   }
 }
 printf("%d result text alignment and native-resolution checks PASS\n",n);n=0;
 /* Question/Surprise triangle lists use the same physical anchor as quads. */
 width=3840;height=2160;ui_scale_percent=100;format_value=2;bubble_valid=1;bubble_x=600;bubble_y=500;
 { const u32 sites[]={0x588b89,0x589855};float tri[15]={600,500,7,.25f,.5f,610,500,7,.75f,.5f,600,510,7,.25f,1};
 for(u32 k=0;k<COUNT(sites);k++){test_site=sites[k];hook_raw(0,tri,3,0);HOST_CHECK(fabsf(out[0]-600)<.001f&&fabsf(out[5]-630)<.001f&&fabsf(out[11]-530)<.001f&&out[2]==7);n++;}}
 bubble_valid=0;printf("%d bubble triangle submissions PASS\n",n);n=0;
 /* Window bubble: CSD panel, text snapshot and untextured page indicator
    all share the native cast pivot. No transform outside the scope. */
 for(u32 ri=0;ri<COUNT(result_res);ri++)for(u32 pct=50;pct<=100;pct+=25){
   width=result_res[ri][0];height=result_res[ri][1];ui_scale_percent=pct;
   float x=width*.4f,y=height*.3f,f=ri?width/1280.f*pct/100.f:1;
   float indicator[12]={x,y,7,x+10,y,7,x,y+10,7,x+10,y+10,7};
   HOST_CHECK(window_bubble_transform(&owner_scope,width,height,x,y)==(ri!=0));
   message_scope_project=1;format_value=1;test_site=0x58a5d1;hook_raw(1,indicator,4,0);
   HOST_CHECK(fabsf(out[0]-x)<.003f&&fabsf(out[3]-(x+10*f))<.003f&&fabsf(out[7]-(y+10*f))<.003f&&out[2]==7);n++;
   message_scope_project=0;hook_raw(1,indicator,4,0);HOST_CHECK(!memcmp(out,indicator,sizeof indicator));n++;
 }
 owner_scope.kind=0;format_value=2;printf("%d Window bubble cast and indicator checks PASS\n",n);n=0;
 /* Test actual class-specific owner policy across the complete new table. */
 for(u32 i=0;i<COUNT(extra_window_classes);i++)for(u32 ri=0;ri<COUNT(result_res);ri++)for(u32 pct=50;pct<=100;pct+=25)for(u32 a=0;a<=4;a++){
   width=result_res[ri][0];height=result_res[ri][1];ui_scale_percent=pct;
   memset(obj,0,sizeof obj);memset(&project,0,sizeof project);
   obj[0]=project.vtable=extra_window_classes[i].vt;obj[0x88/4]=extra_window_classes[i].wrapper;obj[0x90/4]=1;obj[0xac/4]=a;
   float x=width*.3f,y=height*.3f,ox,oy,ex,ey;
   obj[0x38/4]=floatbits(x);obj[0x3c/4]=floatbits(y);obj[0x40/4]=floatbits(100);obj[0x44/4]=floatbits(50);project.owner=(u32)(uintptr_t)obj;
   HOST_CHECK(extra_window_transform(obj,width,height,&owner_scope)==(ri!=0));
   if(ri){HOST_CHECK(owner_map_point(&owner_scope,width,height,x,y,&ox,&oy));HOST_CHECK(owner_map_point(&owner_scope,width,height,x+100,y+50,&ex,&ey));HOST_CHECK(fabsf(ex-ox-100*width/1280.f*pct/100.f)<.004f&&fabsf(ey-oy-50*height/720.f*pct/100.f)<.004f);}
   obj[0x88/4]++;HOST_CHECK(!extra_window_transform(obj,width,height,&owner_scope));n++;
 }
 printf("%d additional window class/anchor cases PASS\n",n);n=0;
 width=3840;height=2160;ui_scale_percent=100;memset(obj,0,sizeof obj);
 obj[0]=0x8b7a64;obj[0x90/4]=1;obj[0xa4/4]=0x30;obj[0x38/4]=floatbits(1338);obj[0x3c/4]=floatbits(1539);obj[0x40/4]=floatbits(2200);obj[0x44/4]=floatbits(30);
 begin_message_scope(obj,width,height);HOST_CHECK(owner_scope.kind==33);float ax,ay;HOST_CHECK(message_anchor(obj,width,height,&ax,&ay)==5&&ax==3538&&ay==1539);
 HOST_CHECK(wide_message_map_x(1338,1338,2200,3)==1338&&wide_message_map_x(3538,1338,2200,3)==3538&&wide_message_map_x(1354,1338,2200,3)==1386);
 HOST_CHECK(wide_message_map_x(3522,1338,2200,3)==3490);message_scope_project=0;owner_scope.kind=0;
 puts("wide reward panel width, border and page anchor PASS");
 for(u32 i=0;i<COUNT(task_window_classes);i++)for(u32 ri=0;ri<COUNT(result_res);ri++)for(u32 pct=50;pct<=100;pct+=25){
   const TaskWindowClass*c=&task_window_classes[i];
   width=result_res[ri][0];height=result_res[ri][1];ui_scale_percent=pct;
   memset(obj,0,sizeof obj);obj[0]=c->vt;
   if(c->anchor && c->anchor!=0xa8){obj[c->anchor/4]=floatbits(width*.4f);obj[c->anchor/4+1]=floatbits(height*.4f);}
   HOST_CHECK(task_window_class(c->vt)==c);
   HOST_CHECK(task_window_transform(c,obj,width,height,width*.4f,height*.4f,&owner_scope)==(ri!=0));
   message_scope_project=1;
   if(c->project) {HOST_CHECK(task_project_matches(c->vt,1,123,0,0));HOST_CHECK(!task_project_matches(c->vt,2,123,0,0));}
   if(c->root_a) HOST_CHECK(task_project_matches(c->vt,1,c->root_a,0,0));
   HOST_CHECK(!task_project_matches(c->vt,1,c->root_a,0x18,0));
   HOST_CHECK(!task_project_matches(c->vt,1,c->root_a,0,1));
   obj[0]++;HOST_CHECK(!task_window_transform(c,obj,width,height,0,0,&owner_scope));n++;
 }
 printf("%d task compositor class/scale/ownership cases PASS\n",n);n=0;
 width=3840;height=2160;ui_scale_percent=100;
 HOST_CHECK(physical_anchor_transform(&owner_scope,35,width,height,300,400));
 clear_icon_tags();memset(records,0,sizeof records);records[0][0]=1001;records[0][2]=floatbits(310);records[0][3]=floatbits(410);records[0][4]=floatbits(10);records[0][5]=floatbits(10);records[0][8]=records[0][9]=0x461c3c00;
 begin_icon_batch(&batch,1,2,0,&owner_scope,width,height);HOST_CHECK(end_icon_batch(&batch,1,2,1,&records[0][0],width,height)==1);
 HOST_CHECK(consume_icon(1,2,1,0,records[0],result,width,height));{float mapped[12];memcpy(mapped,result,sizeof mapped);HOST_CHECK(fabsf(mapped[2]-330)<.002f&&fabsf(mapped[3]-430)<.002f&&fabsf(mapped[4]-30)<.002f);}HOST_CHECK(result[8]==records[0][8]);
 owner_scope.kind=0;message_scope_project=0;puts("compositor high-atlas deferred icon PASS");
 /* Actual title producer provenance and paired native draw sites. Native
    title layout is already logical: centre X=640, underline Y=210. */
 owner_scope.kind=0;menu_owner_scope.kind=0;menu_scope_active=menu_scope_depth=0;
 bubble_valid=move_valid=0;anchor_offset_known=anchor_offset_active=1;
 const u32 title_res[][2]={{1366,768},{1600,900},{1920,1080},{2560,1440},{3840,2160},{7680,4320}};
 const float offsets[]={-20,-7.5f,0,7.5f,20};
 for(u32 ri=0;ri<COUNT(title_res);ri++)for(u32 pct=50;pct<=100;pct++)for(u32 anim=0;anim<COUNT(offsets);anim++){
   width=title_res[ri][0];height=title_res[ri][1];ui_scale_percent=pct;
   float left=640-120+offsets[anim],right=640+120+offsets[anim];
   float title[20]={left,181.5f,7,.25f,.5f,right,181.5f,7,.75f,.5f,left,199.5f,7,.25f,1,right,199.5f,7,.75f,1};
   float line[20]={left,210,7,.25f,.5f,right,210,7,.75f,.5f,left,212,7,.25f,1,right,212,7,.75f,1};
   float original[20];memcpy(original,title,sizeof title);
   memset(stack,0,sizeof stack);stack[0]=0x4b8753;stack[0x13c/4]=0x4b7ae1;stack[(0x13c+0x60)/4]=0x6485d8;
   tag_glyph(stack,g);identify_glyph(g[0x54/4]);HOST_CHECK(glyph_origin==0x4b7ae1&&glyph_outer==0x6485d8);
   float sx=width/1280.f,sy=height/720.f,k=pct/100.f;
   for(u32 sink=0;sink<3;sink++){
     test_site=sink==0?0x4b73da:sink==1?0x4b75e5:0x64866e;
     const float *v=sink==2?line:title;
     hook_raw(1,v,4,0);
     for(u32 i=0;i<4;i++){
       float x=(640+(v[5*i]-640)*k)*sx,y=(210+(v[5*i+1]-210)*k)*sy;
       HOST_CHECK(fabsf(out[5*i]-x)<.004f&&fabsf(out[5*i+1]-y)<.004f);
       HOST_CHECK(!memcmp(out+5*i+2,v+5*i+2,3*sizeof(float)));
       if(pct==100){HOST_CHECK(out[5*i]==v[5*i]*sx&&out[5*i+1]==v[5*i+1]*sy);n++;}
       n+=2;
     }
   }
   HOST_CHECK(!memcmp(title,original,sizeof title));n++;
   /* A glyph from the same helper but a different producer is untouched. */
   stack[(0x13c+0x60)/4]++;tag_glyph(stack,g);identify_glyph(g[0x54/4]);test_site=0x4b75e5;
   hook_raw(1,title,4,0);HOST_CHECK(!memcmp(out,title,sizeof title));n++;
 }
 for(u32 bad=0;bad<2;bad++){
   width=bad?1279:1280;height=bad?1200:720;ui_scale_percent=75;test_site=0x64866e;
   hook_raw(1,v,4,0);HOST_CHECK(!memcmp(out,v,sizeof v));n++;
 }
 printf("%d title/underline paired scale, provenance and legacy parity checks PASS\n",n);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(head+host_font_queue(ROOT)+'\n#include "modules/font_policy.inc"\n'+site_index+raw+csd+compare+main)
 for flags in [['cc','-O2'],['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
  subprocess.run(flags+['-I',str(ROOT),'-include',str(ROOT/'core/ui_scale.h'),'-std=c99','-fno-pie','-no-pie',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
