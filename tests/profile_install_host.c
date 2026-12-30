/* Host test of the real installer and journal against mapped PE copies.
 * All native callbacks, Windows APIs and the legacy offline prepare functions are stubs. */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include "host_image_map.h"
typedef uint8_t u8;typedef uint32_t u32;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define PSU_IMAGE_BASE 0x400000u
#define PSU_IMAGE_SIZE 0xab0000u
#define FEATURE_UI 1
#define FEATURE_TURBO 2
#define FEATURE_RENDER 3
#define FEATURE_TIMING 4
#define FEATURE_INPUT 5
#define FEATURE_DEBUG 6
#define FEATURE_RESOLUTION 7
#define FEATURE_HIGHFPS 8
#define FEATURE_MODERN_CONTROLLER 9
#define FEATURE_SPATIAL_ELEVATION 10
#define FEATURE_AUDIO_DIAGNOSTICS 11
#define FEATURE_SCENE_PRECISION 12
#define FEATURE_PRESENT_PRECISION 13
#ifdef PSU_PRESENT_PRECISION
#define EXPECTED_RENDER_MASK ((1u<<FEATURE_RENDER)|(1u<<FEATURE_PRESENT_PRECISION))
#define EXPECTED_VERIFIED (24+COUNT(clementine_presentation_guards))
#else
#define EXPECTED_RENDER_MASK (1u<<FEATURE_RENDER)
#define EXPECTED_VERIFIED 24
#endif
#define FEATURE_MESH_FILTER 14
#define FEATURE_GRAPHICS 15
#define FEATURE_SCENE_MSAA 16
#define FEATURE_CUTOUT_AA 17
#define FEATURE_PER_PIXEL 18
#define FEATURE_BLOOM 19
#define FEATURE_GRAPHICS_CAPTURE 20
#define FEATURE_LIVE_AO 21
#define FEATURE_SOFT_PARTICLES 22
#define FEATURE_DISPLAY_GRADE 23
#define FEATURE_SDF_FONT 25
#define FEATURE_AUDIO 31
static u32 failed_address, enabled_features, calls, flushes, fail_flush,fail_all_flush,fixture_fault;
static u32 graphics_ao_phases, graphics_msaa_samples, scene_fov_percent=100;static int config_state;
static int scene_camera_requested(void){return 0;}
static int verify_scene_camera(void){return 0;}
static int stage_scene_camera(void){return 0;}
static int scene_camera_live_installed;
static int scene_camera_live_requested(void){return 0;}
static int verify_scene_camera_live(int highfps){(void)highfps;return 0;}
static int stage_scene_camera_live(void){return 0;}
static int feature_enabled(u32 id){return (enabled_features&(1u<<id))!=0;}
static void*GetModuleHandleA(const char*s){(void)s;return (void*)0x400000;}
static void*GetCurrentProcess(void){return 0;}
static int VirtualProtect(void*p,u32 n,u32 mode,u32*old){(void)p;(void)n;(void)mode;*old=0x20;return 1;}
static int FlushInstructionCache(void*p,void*s,u32 n){(void)p;(void)s;(void)n;return ++flushes!=fail_flush&&!fail_all_flush;}
static void OutputDebugStringA(const char*s){(void)s;}
static char*put(char*p,const char*l,const char*s){(void)l;(void)s;return p;}
static char*put_char(char*p,const char*l,char c){(void)l;(void)c;return p;}
static char*dec(char*p,const char*l,u32 n){(void)l;(void)n;return p;}
static void emit(const char* area, char*a, char*b, u32 n){(void)a;(void)b;(void)n;}
#include "../core/patch_journal.inc"
#include "../core/patch_plan.inc"
#define PREPARE(name,id) static int prepare_##name(void){calls|=1u<<(id);return 1;}
/* Fault fixture: same topology as #238 (UI writer inside graphics guard),
 * but deliberately synthetic bytes and destinations, not game code. */
#define FIX_UI 0x500100u
#define FIX_INPUT 0x500200u
static const u8 fix_expected[8]={1,2,3,4,5,6,7,8},fix_replacement[4]={9,9,9,9};
static int prepare_ui(void){
    calls|=1u<<FEATURE_UI;
    return !fixture_fault||(match(FIX_UI+2,fix_expected+2,4)&&stage_patch(FIX_UI+2,fix_replacement,4))?1:-1;
}
PREPARE(turbo,FEATURE_TURBO)
static int prepare_render(void){calls|=1u<<FEATURE_RENDER;return fixture_fault==4?-1:1;}
static int prepare_input(void){
    calls|=1u<<FEATURE_INPUT;
    return !fixture_fault||(match(FIX_INPUT,fix_expected,4)&&stage_patch(FIX_INPUT,fix_replacement,4))?1:-1;
}
PREPARE(resolution,FEATURE_RESOLUTION) PREPARE(highfps,FEATURE_HIGHFPS)
static int prepare_graphics(void){
    calls|=1u<<FEATURE_GRAPHICS;
    if(fixture_fault==1)return match(FIX_UI,fix_expected,8)?1:-1;
    if(fixture_fault==2)return match(FIX_UI,fix_replacement,4)?1:-1;
    if(fixture_fault==5){ /* Deliberately ignore an invalid declaration. */
        (void)stage_patch(FIX_INPUT+32,fix_replacement,4);
    }
    return 1;
}
PREPARE(audio,FEATURE_AUDIO) PREPARE(spatial_elevation,FEATURE_SPATIAL_ELEVATION) PREPARE(audio_diagnostics,FEATURE_AUDIO_DIAGNOSTICS)
#define hook_render_create  0x10001000u
#define hook_render_begin   0x10002000u
#define hook_render_end     0x10003000u
#define hook_render_present 0x10004000u
#define hook_render_reset   0x10005000u
#define hook_render_release 0x10006000u
#include "../core/feature_install.inc"
#include "executable_fixture.h"
static u8 *image;
static void load(const char*path){
    if(!strcmp(path,"--synthetic-clementine")){
        memset(image,0,PSU_IMAGE_SIZE);fixture_clementine_header(image);
        for(u32 i=0;i<COUNT(clementine_render_guards);i++){
            u32 off=clementine_render_guards[i].va-PSU_IMAGE_BASE;
            memcpy(image+off,clementine_render_guards[i].bytes,clementine_render_guards[i].size);
        }
        for(u32 i=0;i<COUNT(clementine_render_sites);i++){
            u32 off=clementine_render_sites[i].va-PSU_IMAGE_BASE;
            memcpy(image+off,clementine_render_sites[i].original,clementine_render_sites[i].size);
        }
#ifdef PSU_PRESENT_PRECISION
        for(u32 i=0;i<COUNT(clementine_presentation_guards);i++){
            u32 off=clementine_presentation_guards[i].va-PSU_IMAGE_BASE;
            memcpy(image+off,clementine_presentation_guards[i].bytes,clementine_presentation_guards[i].size);
        }
#endif
        calls=flushes=fail_flush=0;return;
    }
    FILE*f=fopen(path,"rb");HOST_CHECK(f);fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);HOST_CHECK(n>4096);u8*b=malloc(n);HOST_CHECK(b&&fread(b,1,n,f)==(size_t)n);fclose(f);
    memset(image,0,PSU_IMAGE_SIZE);memcpy(image,b,4096);
    u32 p=pe_id_u32(b+60),count=pe_id_u16(b+p+6),table=p+24+pe_id_u16(b+p+20);
    for(u32 i=0;i<count;i++){u8*s=b+table+i*40;u32 rva=pe_id_u32(s+12),len=pe_id_u32(s+16),raw=pe_id_u32(s+20);HOST_CHECK(rva<=PSU_IMAGE_SIZE&&len<=PSU_IMAGE_SIZE-rva&&raw<=(u32)n&&len<=(u32)n-raw);if(len)memcpy(image+rva,b+raw,len);}
    free(b);calls=flushes=fail_flush=0;
}
int main(int argc,char**argv){
    image=host_image_map((void*)PSU_IMAGE_BASE,PSU_IMAGE_SIZE);HOST_CHECK(image==(void*)PSU_IMAGE_BASE);
    if(argc==2&&!strcmp(argv[1],"--failure-fixture")){
        const u32 request=(1u<<FEATURE_UI)|(1u<<FEATURE_INPUT)|(1u<<FEATURE_MODERN_CONTROLLER)|
            (1u<<FEATURE_RENDER)|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_BLOOM)|(1u<<FEATURE_DEBUG)|(1u<<FEATURE_TIMING);
        for(u32 mode=1;mode<=5;++mode){
            memset(image,0,PSU_IMAGE_SIZE);fixture_clementine_header(image);fixture_u32(image+0x80+80,PSU_IMAGE_SIZE);
            memcpy((void*)FIX_UI,fix_expected,8);memcpy((void*)FIX_INPUT,fix_expected,8);
            fixture_fault=mode;calls=flushes=fail_flush=fail_all_flush=0;enabled_features=request;
            if(mode==1){
                HOST_CHECK(install()==-1&&plan_diagnostic()->kind==PLAN_DEPENDENCY_CONFLICT);
                HOST_CHECK(plan_diagnostic()->owner==FEATURE_UI&&plan_diagnostic()->other_owner==FEATURE_GRAPHICS);
                HOST_CHECK(!flushes&&!memcmp((void*)FIX_UI,fix_expected,8));
                enabled_features=request;
                HOST_CHECK(install_runtime(0,1)==1&&install_attempts==2);
                HOST_CHECK(install_rejected_owners==(1u<<FEATURE_GRAPHICS));
                HOST_CHECK(enabled_features==(request&~((1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_BLOOM))));
                HOST_CHECK(!memcmp((void*)(FIX_UI+2),fix_replacement,4)&&!memcmp((void*)FIX_INPUT,fix_replacement,4));
            }else if(mode==2){
                HOST_CHECK(install_runtime(0,1)==1&&install_rejected_owners==((1u<<FEATURE_UI)|(1u<<FEATURE_GRAPHICS)));
                HOST_CHECK((enabled_features&(1u<<FEATURE_INPUT))&&!memcmp((void*)FIX_UI,fix_expected,8));
            }else if(mode==3){
                fail_flush=1;HOST_CHECK(install_runtime(0,1)==1&&install_rejected_owners==(1u<<FEATURE_UI));
                HOST_CHECK(!memcmp((void*)FIX_UI,fix_expected,8)&&!memcmp((void*)FIX_INPUT,fix_replacement,4));
            }else if(mode==5){
                HOST_CHECK(install()==-1&&plan_diagnostic()->kind==PLAN_UNVERIFIED_WRITE&&!flushes);
                enabled_features=request;
                HOST_CHECK(install_runtime(0,1)==1&&install_rejected_owners==(1u<<FEATURE_GRAPHICS));
                HOST_CHECK(!memcmp((void*)(FIX_UI+2),fix_replacement,4)&&!memcmp((void*)FIX_INPUT,fix_replacement,4));
            }else{
                HOST_CHECK(install_runtime(0,1)==1&&install_rejected_owners==(1u<<FEATURE_RENDER));
                HOST_CHECK(!(enabled_features&((1u<<FEATURE_RENDER)|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_BLOOM)|(1u<<FEATURE_DEBUG))));
                HOST_CHECK((enabled_features&(1u<<FEATURE_UI))&&(enabled_features&(1u<<FEATURE_INPUT)));
            }
        }
        memset(image,0,PSU_IMAGE_SIZE);fixture_clementine_header(image);fixture_u32(image+0x80+80,PSU_IMAGE_SIZE);
        memcpy((void*)FIX_UI,fix_expected,8);memcpy((void*)FIX_INPUT,fix_expected,8);
        fixture_fault=3;enabled_features=request;fail_all_flush=1;flushes=0;
        HOST_CHECK(install_runtime(0,1)==-3&&plan_diagnostic()->kind==PLAN_ROLLBACK_INCOMPLETE&&install_attempts==1);
        puts("PASS strict rejection, dependency and declaration conflicts, ignored staging failure, owner rollback, render dependants, incomplete rollback no retry");
        host_image_unmap(image,PSU_IMAGE_SIZE);return 0;
    }
    if(argc==3&&!strcmp(argv[1],"--gate-psuc")){
        load(argv[2]);enabled_features=~0u;HOST_CHECK(install_with_config(install_expand,0)==1&&active_executable==PSU_EXEC_PSUC&&enabled_features==EXPECTED_RENDER_MASK&&plan_count==6);
        for(u32 j=0;j<32;++j)for(u32 k=j;k<32;++k){
            u32 request=(1u<<j)|(1u<<k),expected=request&EXPECTED_RENDER_MASK;
            if(expected&(1u<<FEATURE_PRESENT_PRECISION))expected|=1u<<FEATURE_RENDER;
            load(argv[2]);enabled_features=request;
            HOST_CHECK(install_with_config(install_expand,0)==1&&enabled_features==expected);
            HOST_CHECK(plan_count==(expected&(1u<<FEATURE_RENDER)?6u:0u));
        }
#ifdef PSU_PRESENT_PRECISION
        load(argv[2]);image[clementine_presentation_guards[0].va-PSU_IMAGE_BASE]^=1;
        enabled_features=EXPECTED_RENDER_MASK;
        HOST_CHECK(install_with_config(install_expand,0)==-1&&plan_diagnostic()->owner==FEATURE_PRESENT_PRECISION&&!flushes);
        enabled_features=EXPECTED_RENDER_MASK;
        HOST_CHECK(install_runtime(install_expand,0)==1&&install_attempts==2&&enabled_features==(1u<<FEATURE_RENDER)&&plan_count==6);
        HOST_CHECK(install_rejected_owners==(1u<<FEATURE_PRESENT_PRECISION));
#endif
        puts("PASS PSUC expanded all-active and 528 single/pair request plans, presentation isolation");host_image_unmap(image,PSU_IMAGE_SIZE);return 0;
    }
    HOST_CHECK(argc==5);
    u8*original=malloc(PSU_IMAGE_SIZE);HOST_CHECK(original);
    load(argv[1]);enabled_features=~0u;HOST_CHECK(install()==1&&active_executable==PSU_EXEC_AOTI_OFFLINE&&enabled_features==~0u&&calls==((1u<<1)|(1u<<2)|(1u<<3)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<10)|(1u<<11)|(1u<<15)|(1u<<31))&&plan_count==0);
    for(int i=2;i<=3;i++){load(argv[i]);memcpy(original,image,PSU_IMAGE_SIZE);enabled_features=~0u;HOST_CHECK(install()==-1&&!enabled_features&&!calls&&!plan_count&&!flushes&&!memcmp(image,original,PSU_IMAGE_SIZE));}
    load(argv[4]);memcpy(original,image,PSU_IMAGE_SIZE);enabled_features=~0u;HOST_CHECK(install()==1&&active_executable==PSU_EXEC_PSUC&&enabled_features==EXPECTED_RENDER_MASK&&!calls&&plan_count==6&&verified_count==EXPECTED_VERIFIED&&flushes==6);
    for(u32 i=0;i<6;i++){HOST_CHECK(plan[i].feature==FEATURE_RENDER);HOST_CHECK(!memcmp(image+plan[i].site-PSU_IMAGE_BASE,plan[i].replacement,plan[i].length));memcpy(original+plan[i].site-PSU_IMAGE_BASE,plan[i].replacement,plan[i].length);}
    HOST_CHECK(!memcmp(original,image,PSU_IMAGE_SIZE));
    for(u32 i=1;i<=6;i++){load(argv[4]);memcpy(original,image,PSU_IMAGE_SIZE);enabled_features=~0u;fail_flush=i;HOST_CHECK(install()==-2&&!calls&&!journal_count&&!memcmp(image,original,PSU_IMAGE_SIZE));}
    load(argv[4]);image[clementine_render_guards[0].va-PSU_IMAGE_BASE]^=1;memcpy(original,image,PSU_IMAGE_SIZE);enabled_features=~0u;HOST_CHECK(install()==-1&&!calls&&!plan_count&&!flushes&&!memcmp(image,original,PSU_IMAGE_SIZE));
    load(argv[4]);memcpy(original,image,PSU_IMAGE_SIZE);enabled_features=(1u<<FEATURE_UI)|(1u<<FEATURE_HIGHFPS);HOST_CHECK(install()==1&&!enabled_features&&!calls&&!plan_count&&!flushes&&!memcmp(image,original,PSU_IMAGE_SIZE));
    unsigned mutations=0;
    for(u32 family=0;family<2;family++){
        u32 count=family?COUNT(clementine_render_sites):COUNT(clementine_render_guards);
        for(u32 i=0;i<count;i++){
            u32 site=family?clementine_render_sites[i].va:clementine_render_guards[i].va;
            u32 size=family?clementine_render_sites[i].size:clementine_render_guards[i].size;
            for(u32 j=0;j<size;j++){
                load(argv[4]);image[site-PSU_IMAGE_BASE+j]^=1;memcpy(original,image,PSU_IMAGE_SIZE);
                enabled_features=~0u;HOST_CHECK(install()==-1&&!calls&&!plan_count&&!flushes&&!memcmp(image,original,PSU_IMAGE_SIZE));mutations++;
            }
        }
    }
    for(u32 i=0;i<32;i++){
        load(argv[4]);enabled_features=1u<<i;
        HOST_CHECK(install()==1&&enabled_features==((1u<<i)&EXPECTED_RENDER_MASK)&&!calls&&plan_count==(i==FEATURE_RENDER?6u:0u));
    }
#ifdef PSU_PRESENT_PRECISION
    unsigned precision_mutations=0;
    for(u32 i=0;i<COUNT(clementine_presentation_guards);i++)for(u32 j=0;j<clementine_presentation_guards[i].size;j++){
        load(argv[4]);image[clementine_presentation_guards[i].va-PSU_IMAGE_BASE+j]^=1;
        memcpy(original,image,PSU_IMAGE_SIZE);enabled_features=EXPECTED_RENDER_MASK;
        HOST_CHECK(install()==-1&&!plan_count&&!flushes&&!calls&&!memcmp(image,original,PSU_IMAGE_SIZE));precision_mutations++;
    }
    enabled_features=1u<<FEATURE_RENDER;HOST_CHECK(install()==1&&plan_count==6&&verified_count==24);
    printf("%u presentation guard byte mutations; disabled precision leaves lifecycle available PASS\n",precision_mutations);
#endif
    printf("offline dispatch, reference/unknown refusal, %s six renderer writes, six rollback injections, %u dependency mutations, all 32 single-bit masks PASS\n",!strcmp(argv[4],"--synthetic-clementine")?"synthetic-fixture":"actual-file",mutations);
    free(original);host_image_unmap(image,PSU_IMAGE_SIZE);return 0;
}
