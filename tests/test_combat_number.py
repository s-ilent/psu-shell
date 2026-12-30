"""Native sprite-number centring: host execution of the real adapters.
The native renderer's two vector scales have different purposes. This test
mocks only the original renderer/cdecl vector multiplication, not gameplay.
"""
from _repo import ROOT as _REPO_ROOT
import re, struct, tempfile, subprocess, argparse
from pathlib import Path

root = _REPO_ROOT
s = (root/'modules/geometry_policy.inc').read_text()
policy = s[s.index('static float combat_number_factor'):]
s = (root/'trace.c').read_text()
adapters = s[s.index('/* Native register ABI: ECX value'):s.index('#include "core/render_lifecycle.inc"')]
head = r'''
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
#include <math.h>
#include <string.h>
#include "ui_scale.h"
typedef uint32_t u32;
#define __fastcall
#define __cdecl
static u32 width=3840,height=2160;
#define PSU_SCREEN_WIDTH (&width)
#define PSU_SCREEN_HEIGHT (&height)
static void mock_render(u32 value,void *obj,const float *pos,float alpha,float scale);
static float* mock_vec(float *out,const float *in,float scale){
    out[0]=in[0]*scale;out[1]=in[1]*scale;return out;
}
#define PSU_NUMBER_RENDER mock_render
#define PSU_NUMBER_RISE_A 0x595eb0
#define PSU_NUMBER_RISE_B 0x595f80
#define PSU_NUMBER_RISE_C 0x596000
#define PSU_NUMBER_VEC_SCALE mock_vec
'''
body = r'''
static unsigned n,calls,depth,nest;
static u32 expected_value=42;
static int object;
static float expected_pos[2]={1920,900},expected_alpha=.75f,expected_native=1;
static float expected_factor;
static float glyph[2]={64,32};
static void ck(int v){HOST_CHECK(v);n++;}
static int near(float a,float b){return fabsf(a-b)<.002f;}
static void mock_render(u32 value,void *obj,const float *pos,float alpha,float scale){
    float half[2],extent[2],other[2],factor=expected_factor;
    calls++;
    ck(value==expected_value&&obj==&object&&pos==expected_pos&&alpha==expected_alpha);
    if(isnan(expected_native))ck(isnan(scale));
    else ck(scale==expected_native*factor);
    ck(combat_number_active_factor==factor);
    ck(hook_combat_number_half(half,glyph,.5f)==half);
    mock_vec(extent,glyph,scale);
    for(int j=0;j<2;j++){
        ck(near(half[j],glyph[j]*.5f*factor));
        /* Preserve the native displacement caused by the animation scale,
           not the absolute pixel offset from the unscaled width. */
        if(isfinite(scale)){
            float left=pos[j]-half[j],right=left+extent[j];
            ck(near(left,pos[j]+(-glyph[j]*.5f)*factor));
            ck(near(right,pos[j]+(-glyph[j]*.5f+glyph[j]*expected_native)*factor));
        }
    }
    hook_combat_number_half(other,glyph,.25f);
    ck(near(other[0],glyph[0]*.25f)&&near(other[1],glyph[1]*.25f));
    if(nest&&!depth){
        u32 w=width,h=height;float native=expected_native;
        depth++;width=1280;height=720;expected_native=2;expected_factor=1;
        hook_combat_number(value,obj,pos,alpha,expected_native);
        width=w;height=h;expected_native=native;expected_factor=factor;depth--;
        ck(combat_number_active_factor==factor);
        hook_combat_number_half(other,glyph,.5f);ck(near(other[0],half[0]));
    }
}
int main(void){
    const u32 dims[][2]={{1280,720},{1600,900},{1920,1080},{2560,1440},{3840,2160},{7680,4320},{1920,1200},{3440,1440},{0,0},{32768,18432}};
    const float anim[]={.125f,.5f,.75f,1,1.5f,3,64,0,-1,65,NAN,INFINITY};
    for(unsigned r=0;r<sizeof(dims)/sizeof(dims[0]);r++)for(unsigned pct=50;pct<=100;pct++)for(unsigned a=0;a<sizeof(anim)/sizeof(anim[0]);a++){
        width=dims[r][0];height=dims[r][1];ui_scale_percent=pct;expected_native=anim[a];
        expected_factor=(r>0&&r<8&&anim[a]>0&&anim[a]<=64)?((float)width/1280.0f<(float)height/720.0f?(float)width/1280.0f:(float)height/720.0f)*((float)pct/100.0f):1;
        hook_combat_number(expected_value,&object,expected_pos,expected_alpha,expected_native);
        ck(combat_number_active_factor==1);
    }
    width=3840;height=2160;ui_scale_percent=75;expected_native=1.5f;expected_factor=2.25f;nest=1;
    hook_combat_number(expected_value,&object,expected_pos,expected_alpha,expected_native);
    ck(combat_number_active_factor==1);
    float half[2];hook_combat_number_half(half,glyph,.5f);ck(half[0]==32&&half[1]==16);
    printf("%u combat-number centring, animation parity, scope and guard checks PASS (%u mocked native calls)\n",n,calls);
}
'''
# The exact x86 call targets and signatures are also checked against the local PE.
p=argparse.ArgumentParser();p.add_argument('--exe',type=Path);a=p.parse_args()
if a.exe:
    b=a.exe.read_bytes();pe=struct.unpack_from('<I',b,60)[0];opt=pe+24
    base=struct.unpack_from('<I',b,opt+28)[0];assert base==0x400000
    sec=opt+struct.unpack_from('<H',b,pe+20)[0]
    sections=[struct.unpack_from('<IIII',b,sec+40*j+8) for j in range(struct.unpack_from('<H',b,pe+6)[0])]
    def at(va,n):
        for _,rva,size,raw in sections:
            d=va-base-rva
            if 0<=d and d+n<=size:return b[raw+d:raw+d+n]
        raise AssertionError(hex(va))
    profile=(root/'profiles/aoti_offline.h').read_text()
    for name in ('HALF_CONTEXT','EXTENT_CONTEXT','SUB_CONTEXT','VEC_SCALE'):
        va=int(re.search(r'^#define PSU_NUMBER_'+name+r' (0x[0-9a-f]+)',profile,re.M)[1],16)
        sig=bytes(int(x,16) for x in re.search(r'^#define PSU_NUMBER_'+name+r'_SIG \{([^}]+)\}',profile,re.M)[1].split(','))
        assert at(va,len(sig))==sig,name
    for site,target in [(0x595f6a,0x5960c0),(0x595fe7,0x5960c0),(0x5960b4,0x5960c0),(0x59636b,0x779e20),(0x596382,0x779e20),(0x596399,0x779e40)]:
        op,disp=struct.unpack('<Bi',at(site,5));assert op==0xe8 and site+5+disp==target,hex(site)
    print('10 native combat-number call/context signatures PASS')
with tempfile.TemporaryDirectory() as d:
    d=Path(d);(d/'test.c').write_text(head+policy+adapters+body)
    subprocess.run(['cc','-O2','-I',str(root/'core'),str(d/'test.c'),'-lm','-o',str(d/'test')],check=True)
    subprocess.run([str(d/'test')],check=True)
