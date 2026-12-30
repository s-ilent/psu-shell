"""Exercise actual raw vertex hook + input owner guard against recorded v0.22 bounds."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
from pathlib import Path
import re, tempfile, subprocess
s=source()
site_index=Path("modules/profile_config.inc").read_text().split("/* Both UI draw inventories",1)[1]
site_index="/* Both UI draw inventories"+site_index
policy=s[s.index('static int anchor_delta'):s.index('static u32 menu_scope_depth')]
font=s[s.index('static int menu_font_delta'):s.index('static unsigned font_samples')]
owner=s[s.index('static int creation_input_owner'):s.index('static int creation_input_anchor')]
hook=s[s.index('static __declspec(noinline) void __cdecl hook_raw'):s.index('static __declspec(naked) void hook_bubble_raw')].replace('__declspec(noinline) ','').replace('__cdecl ','')
for addr,name in [('0x9affd0','format_value'),('0xa6c750','width'),('0xa6c754','height')]:hook=hook.replace('*(volatile u32*)'+addr,name)
# Substitute exactly one native stack observation of each kind, irrespective of formatting.
for expression, replacement in [
    (r'\(u32\)\s*_ReturnAddress\(\)\s*-\s*5', 'test_site'),
    (r'\(\(const\s+u32\s*\*\)\s*_AddressOfReturnAddress\(\)\)\s*\[\s*0x50\s*/\s*4\s*\]', '0'),
]:
    hook, count = re.subn(expression, replacement, hook)
    assert count == 1, expression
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
#include <string.h>
typedef uint32_t u32;typedef uint8_t u8;typedef void *HANDLE;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define HOST_TEST 1
#define EXPERIMENT 13
#define WORLD_DIALOGUE 1
#define WORLD_LABELS 1
#define WORLD_REFINEMENT 1
static u32 format_value=1,width=3840,height=2160,anchor_offset_known=1,anchor_offset_active=1;
static u32 test_site=0x4b60ea,raw_sites[]={0x4b60ea,0x4b73d5,0x4b75e0,0x4b767b};
static u8 raw_samples[COUNT(raw_sites)],raw_scaled_samples[COUNT(raw_sites)];
static u32 bubble_valid=0,move_valid=0,glyph_origin,glyph_outer,glyph_menu,glyph_bubble,glyph_enqueue;
static float bubble_x,bubble_y,move_x,move_y,glyph_ax=219,glyph_ay=378;
static u32 input_object[0x690/4];static int live=1;
static int eligible(u32 w,u32 h){return psu_ui_scaled_display(w,h);}
static HANDLE GetProcessHeap(void){return (HANDLE)1;}
static void *HeapAlloc(HANDLE h,u32 flags,u32 n){return malloc(n);}
static void HeapFree(HANDLE h,u32 flags,void *p){free(p);}
static u32 floatbits(float f){union{u32 u;float f;}v;v.f=f;return v.u;}
static float out[20];
static void real_draw(u32 p,const void *v,u32 n,float d){memcpy(out,v,n*(format_value==1?3:5)*4);}
static char *put_char(char *p,const char *limit,char c){return p;}
static char *put(char *p,const char *limit,const char *s){return p;}
static char *hex(char *p,const char *limit,u32 n){return p;}
static char *dec(char *p,const char *limit,u32 n){return p;}
static void emit(const char* area, char *p, char *e, u32 capacity){}
static void log_font(u32 a,u32 b,u32 c,float d,float e,float f,float g,u32 h,u32 i,int j,int k,float l,float m){}
'''
main=r'''
int main(void){int n=0;u8 *b=(u8*)input_object;
 input_object[0x648/4]=0x5a8160;input_object[0x64c/4]=0x5a8600;input_object[2]=1;b[0xe]=b[0x682]=1;
 HOST_CHECK(creation_input_owner(input_object));HOST_CHECK(!creation_input_owner(0));n+=2;
 float v[20]={280,380,123,282,380,123,280,398,123,282,398,123};
 for(int i=0;i<100;i++){hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-402)<.001&&fabsf(out[1]-384)<.001&&fabsf(out[10]-438)<.001&&out[2]==123);n++;}
 HOST_CHECK(raw_samples[0]==3&&raw_scaled_samples[0]==3);n++;
 for(int i=0;i<6;i++){
   if(i==0)input_object[0x648/4]=0;else if(i==1)input_object[0x64c/4]=0;else if(i==2)b[0xe]=0;else if(i==3)b[0x682]=0;else if(i==4)input_object[2]=3;else live=0;
   hook_raw(1,v,4,0);HOST_CHECK(out[0]==280&&out[1]==380);n++;
   input_object[0x648/4]=0x5a8160;input_object[0x64c/4]=0x5a8600;input_object[2]=1;b[0xe]=b[0x682]=1;live=1;
 }
 width=1280;height=720;hook_raw(1,v,4,0);HOST_CHECK(out[0]==280);n++;
 width=1920;height=1200;hook_raw(1,v,4,0);HOST_CHECK(fabsf(out[0]-310.5f)<.001&&fabsf(out[1]-381.f)<.001);n++;
 width=3840;height=2160;test_site=0x4b767b;hook_raw(1,v,4,0);HOST_CHECK(out[0]==280);n++;
 /* Queue tag holds the original pivot after input closes. */
 test_site=FONT_SITE;raw_sites[2]=FONT_SITE;format_value=2;glyph_bubble=5;live=0;
 float g[20]={281,397,17,0.25,0.5,293,397,17,0.75,0.5,281,414,17,0.25,1,293,414,17,0.75,1};
 hook_raw(1,g,4,0);HOST_CHECK(fabsf(out[0]-405)<.001&&fabsf(out[1]-435)<.001&&out[2]==17&&out[3]==.25);n++;
 glyph_bubble=0;hook_raw(1,g,4,0);HOST_CHECK(out[0]==281);n++;
 printf("%d name input owner, raw hook, lifetime and glyph checks PASS\n",n);return 0;}
'''
# Exact compiled profile's font call site, not a guessed return address.
site=re.search(r'#define PSU_FONT_DRAW_SITE_B (0x[0-9a-f]+)',Path('profiles/aoti_offline.h').read_text())[1]
main=main.replace('FONT_SITE',site)
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(preamble+owner+'\nstatic int creation_input_anchor(float *x,float *y){if(!live||!creation_input_owner(input_object))return 0;*x=219;*y=378;return 1;}\n'+policy+font+site_index+hook+main);subprocess.run(['cc','-include',str(_REPO_ROOT/'core/ui_scale.h'),'-std=c99','-O2',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
