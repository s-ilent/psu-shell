#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef uint32_t u32;typedef int32_t GHR;
#include "world_ao_policy.inc"
static void *vt[120],*blobvt[5],**device=vt;
static const char pl_ps_source[]="shader source",ns_ao_ps_source[]="native source";
#define GM(o,n,T) ((T)(*(void***)(o))[n])
typedef void*(*GBPointer)(void*);typedef GHR(*Gshader)(void*,void*,void**);
typedef GHR(*GBCompile)(const void*,u32,const char*,const void*,void*,const char*,const char*,u32,u32,void**,void**);
typedef struct {void**vt;int code;} Obj;
static unsigned alive,compiled,created,errors,fail_compile,fail_create,no_compiler;
static void ms_release(void**p){if(*p){free(*p);alive--;*p=0;}}
static void*make(void**v){Obj*o=calloc(1,sizeof *o);assert(o);o->vt=v;alive++;return o;}
static void*pointer(void*b){return &((Obj*)b)->code;}
static GHR shader(void*d,void*p,void**out){assert(d==&device&&p);created++;if(fail_create){*out=make(0);return -1;}*out=make(0);return 0;}
static GHR compile(const void*s,u32 n,const char*source,const void*defs,void*inc,const char*entry,const char*target,u32 a,u32 b,void**blob,void**err){
    const char*const*macros=defs;assert(((s==pl_ps_source&&n==sizeof pl_ps_source-1)||(s==ns_ao_ps_source&&n==sizeof ns_ao_ps_source-1))&&source&&entry&&!strcmp(target,"ps_3_0")&&!inc&&!a&&!b);
    assert(!strcmp(macros[0],"PSU_FORWARD_AO")&&!strcmp(macros[1],"1")&&!macros[2]&&!macros[3]);compiled++;
    if(fail_compile){*err=make(0);return -1;}*blob=make(blobvt);return 0;
}
static GBCompile gb_get_compiler(void){return no_compiler?0:compile;}
static void gp_compiler_diagnostic(void*e,const char*s){assert(s);errors++;}
static void g_msg(const char*s){assert(s);}
static char*put(char*b,const char*s){return b+sprintf(b,"%s",s);}
static char*g_hex(char*b,const char*s,u32 n){return b+sprintf(b,"%s%x",s,n);}
static void g_emit(char*b,char*q){assert(q>b);}
#include "graphics_forward_shader.inc"
int main(void){vt[106]=shader;blobvt[3]=pointer;
    static const char*expected[RP_KIND_COUNT]={"LitAOReplacePS","LitMaterialAOReplacePS",0,0,0,"WorldFixedColourAO","WorldFixedTextureAO","WorldFixedTwoStageAO","NativeNAO","NativeT1NAO","BakedC1T0AO","BakedC2T0AO","BakedT1AO","BakedT1StrictAO","BakedTerrainAO","BakedInvertedAO","BakedTerrainAO","BakedT1AO","BakedCallbackAO","BakedCallbackDesertAO","BakedT1AO"};
    for(u32 k=0;k<RP_KIND_COUNT;k++){u32 i=fw_shader_index(k);assert(expected[k]?i<FW_SHADER_COUNT&&!strcmp(expected[k],fw_shader_entries[i]):i==FW_SHADER_COUNT);}
    assert(fw_shader_index(RP_KIND_COUNT)==FW_SHADER_COUNT&&fw_shader_index(UINT32_MAX)==FW_SHADER_COUNT);
    fw_probe_shaders(&device);assert(compiled==15&&created==15&&alive==15&&fw_ready==0x7fff&&!fw_failed);
    fw_probe_shaders(&device);assert(compiled==15&&created==15&&alive==15);
    fw_shader_free();assert(!alive&&!fw_ready&&!fw_failed);
    for(u32 k=0;k<RP_KIND_COUNT;k++){u32 i=fw_shader_index(k);if(i==FW_SHADER_COUNT)continue;
        for(u32 f=0;f<3;f++){fail_compile=f==0;fail_create=f==1;no_compiler=f==2;
            assert(!fw_shader(&device,k)&&fw_failed==(1u<<i)&&!alive&&!fw_ready);u32 n=compiled;assert(!fw_shader(&device,k)&&compiled==n);
            fail_compile=fail_create=no_compiler=0;fw_probe_shaders(&device);assert(alive==14&&fw_ready==(0x7fffu^(1u<<i)));fw_shader_free();assert(!alive);
        }
    }
    puts("18 forward receiver mappings, 15 unique shader variants, 54 isolated failure paths, cache reuse and cleanup PASS");return 0;
}
