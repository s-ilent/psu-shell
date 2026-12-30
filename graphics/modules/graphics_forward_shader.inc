/* Independent cache: forward compiler failure must not disable replay. */
#include "forward_shader_policy.inc"
static void*fw_shaders[FW_SHADER_COUNT], *fw_pixel_shaders[2];
static u32 fw_pixel_failed;
static u32 fw_ready,fw_failed;
static void fw_shader_free(void){
    for(u32 i=0;i<FW_SHADER_COUNT;i++)ms_release(&fw_shaders[i]);for(u32 i=0;i<2;i++)ms_release(&fw_pixel_shaders[i]);fw_ready=fw_failed=fw_pixel_failed=0;
}
static void*fw_shader(void*d,u32 kind){
    static const struct {const char*name,*definition;} defines[]={{"PSU_FORWARD_AO","1"},{0,0}};
    u32 i=fw_shader_index(kind);void*blob=0,*err=0;GBCompile compile;GHR h=-1;
    if(i>=FW_SHADER_COUNT||(fw_failed&(1u<<i)))return 0;
    if(fw_shaders[i])return fw_shaders[i];
    compile=gb_get_compiler();
    if(compile){
        h=compile(rp_native_material(kind)?ns_ao_ps_source:pl_ps_source,rp_native_material(kind)?sizeof(ns_ao_ps_source)-1:sizeof(pl_ps_source)-1,"PSU forward AO",defines,0,fw_shader_entries[i],"ps_3_0",0,0,&blob,&err);
        if(h>=0&&blob)h=GM(d,106,Gshader)(d,GM(blob,3,GBPointer)(blob),&fw_shaders[i]);
    }
    if(h<0||!fw_shaders[i]){
        gp_compiler_diagnostic(err,"forward AO compiler: ");ms_release(&fw_shaders[i]);fw_failed|=1u<<i;g_msg(fw_shader_entries[i]);
    }else fw_ready|=1u<<i;
    ms_release(&blob);ms_release(&err);return fw_shaders[i];
}
/* Deliberately only called during an existing diagnostic capture, after
 * capture rendering and readback. No first-use compilation in live play. */
static void fw_probe_shaders(void*d){
    for(u32 kind=0;kind<RP_KIND_COUNT;kind++)if(fw_shader_index(kind)<FW_SHADER_COUNT)fw_shader(d,kind);
    char b[160],*q=g_hex(put(b,"forward AO compilation")," ready=",fw_ready);g_emit(b,g_hex(q," failed=",fw_failed));
}

static void* fw_shader_material(void*d,u32 kind,u32 pixel_lit)
{
    if(!pixel_lit)return fw_shader(d,kind);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if(!rp_native_normal(kind))return 0;
    u32 i=kind==RP_NATIVE_T1N;void*blob=0,*err=0;GBCompile compile;GHR h=-1;
    static const struct {const char*name,*definition;} defines[]={{"PSU_FORWARD_AO","1"},{"PSU_NATIVE_PIXEL_LIGHT","1"},{0,0}};
    if(fw_pixel_failed&(1u<<i))return 0;
    if(fw_pixel_shaders[i])return fw_pixel_shaders[i];
    compile=gb_get_compiler();
    if(compile){
        h=compile(ns_ao_ps_source,sizeof(ns_ao_ps_source)-1,"PSU forward native pixel AO",defines,0,i?"NativeT1NAOPixel":"NativeNAOPixel","ps_3_0",0,0,&blob,&err);
        if(h>=0&&blob)h=GM(d,106,Gshader)(d,GM(blob,3,GBPointer)(blob),&fw_pixel_shaders[i]);
    }
    if(h<0||!fw_pixel_shaders[i]){gp_compiler_diagnostic(err,"forward native pixel AO compiler: ");ms_release(&fw_pixel_shaders[i]);fw_pixel_failed|=1u<<i;}
    ms_release(&blob);ms_release(&err);return fw_pixel_shaders[i];
#else
    return 0;
#endif
}
