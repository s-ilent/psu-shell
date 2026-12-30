"""Host tests of actual shared framework; optional mapped-PE plan parity check.
No native x86 instructions are executed. Linux host uses low-address mmap.
"""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import re, struct, subprocess, tempfile, sys, os
from source_slice import declaration_range, u32_array_declaration
ROOT=_REPO_ROOT

def read(p):return (ROOT/p).read_text()

def includes(*paths):
    return ''.join(f'#include "{path}"\n' for path in paths)
head=r'''
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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
#include "tests/host_image_map.h"
typedef uint32_t u32;typedef uint8_t u8;typedef void* HANDLE;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define HOST_TEST 1
#define OWNER_SCOPE 1
#define ICON_QUEUE_SCOPE 1
#define EXPERIMENT 13
#define WORLD_LABELS 1
#define WORLD_REFINEMENT 1
#define WORLD_DIALOGUE 1
#define RADAR_REFINEMENT 1
static u32 failed_address,protects,flushes,fail_flush,fail_protect;
static u32 protection[4096];
static int VirtualProtect(void *p,u32 n,u32 mode,u32 *old){u32 index=((uintptr_t)p-0x400000)>>12;HOST_CHECK(index<COUNT(protection));HOST_CHECK(((uintptr_t)p&4095)+n<=4096);*old=protection[index];if(++protects==fail_protect)return 0;protection[index]=mode;return 1;}
static void* GetCurrentProcess(void){return 0;}
static int FlushInstructionCache(void *p,void *s,u32 n){return ++flushes!=fail_flush;}
static void OutputDebugStringA(const char*s){}
static void* GetModuleHandleA(const char*s){return (void*)0x400000;}
static char *put(char*p,const char*l,const char*s){return p;}static char *put_char(char*p,const char*l,char c){return p;}static char *dec(char*p,const char*l,u32 n){return p;}static void emit(const char* area, char*a, char*b, u32 n){}
'''
core=includes('core/config.inc','core/patch_journal.inc','core/patch_plan.inc')
main=r'''
static void reset(void){plan_reset();image_base=0x400000;image_size=0xab0000;protects=flushes=fail_flush=fail_protect=0;for(u32 i=0;i<COUNT(protection);i++)protection[i]=i&1?0x20:0x02;}
static void unit(void){
    /* Exercise actual config expansion before/after profile admission. */
    for(int overlay=0;overlay<=1;overlay++){
        for(u32 id=0;id<=PSU_EXEC_PSU_ONLINE;id++){
            u32 caps=psu_executable_capabilities((PsuExecutable)id);
            for(u32 i=0;i<32;i++)for(u32 j=0;j<32;j++){
                u32 requested=(1u<<i)|(1u<<j);
                u32 actual=psu_effective_requested_features((PsuExecutable)id,requested,overlay,config_effective_features);
                HOST_CHECK(actual==(config_effective_features(requested&caps,overlay)&caps));
                if(!(requested&caps))HOST_CHECK(!actual);
                if(id==PSU_EXEC_AOTI_OFFLINE)HOST_CHECK(actual==config_effective_features(requested,overlay));
            }
        }
        HOST_CHECK(!psu_effective_requested_features(PSU_EXEC_PSUC,(1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST),overlay,config_effective_features));
    }
    puts("12,288 profile request pairs before/after dependency expansion PASS");
    /* Admission and failure pruning use the same hard edges. Removing any
       owner must leave no surviving policy dependent on that missing owner. */
    for(int overlay=0;overlay<=1;++overlay)for(u32 a=1;a<32;++a)for(u32 b=1;b<32;++b){
        u32 requested=(1u<<a)|(1u<<b),admitted=install_expand(requested,overlay);
        for(u32 failed=1;failed<32;++failed){
            u32 rejected=1u<<failed,remaining=install_prune(admitted,rejected,0);
            HOST_CHECK(!(remaining&rejected)&&!(remaining&~admitted));
            for(u32 j=0;j<INSTALL_DEPENDENCY_COUNT;++j)
                if(remaining&install_dependencies[j].consumers)
                    HOST_CHECK((remaining&install_dependencies[j].requires)==install_dependencies[j].requires);
            HOST_CHECK(install_prune(remaining,rejected,0)==remaining);
        }
    }
    puts("59,582 single-owner rejection / request-pair / frontend cases PASS");
    u32 flags=123;
    HOST_CHECK(parse_config("",0,&flags)&&flags==FEATURE_DEFAULT_MASK&&ca_valid(&ca_config));
    const char *native="[Features]\nModernControllers=0\n";HOST_CHECK(parse_config(native,strlen(native),&flags)&&flags==(FEATURE_DEFAULT_MASK&~(1u<<FEATURE_MODERN_CONTROLLER))&&config_effective_features(flags,0)==(flags|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)));
    const char *cfg="[Display]\nWidth=2560\nHeight=1440\n";
    HOST_CHECK(parse_config(cfg,strlen(cfg),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_RESOLUTION))&&display_width==2560&&display_height==1440);
    const char *bad[]={"[Display]\nWidth=2560\n", "[Display]\nWidth=2560\nHeight=0\n", "[Display]\nWidth=2560\nWidth=2560\nHeight=1440\n", "[Display]\nWidth=1279\nHeight=1200\n", "[Display]\nWidth=1920\nHeight=2560\n", "[Display]\nWidth=4294967296\nHeight=720\n", "[Display]\nWidth=-1280\nHeight=720\n", "[Display]\nWidth=640\nHeight=360\n"};
    for(u32 i=0;i<COUNT(bad);i++)HOST_CHECK(!parse_config(bad[i],strlen(bad[i]),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_RESOLUTION))&&display_width==2560&&display_height==1440);
    cfg="[Display]\nWidth=1366\nHeight=768\n";HOST_CHECK(parse_config(cfg,strlen(cfg),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_RESOLUTION))&&display_width==1366&&display_height==768);
    cfg="[Display]\nWidth=3440\nHeight=1440\n";HOST_CHECK(parse_config(cfg,strlen(cfg),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_RESOLUTION))&&display_width==3440&&display_height==1440);
    cfg="[Display]\nWidth=0\nHeight=0\n";HOST_CHECK(parse_config(cfg,strlen(cfg),&flags)&&flags==FEATURE_DEFAULT_MASK&&!display_width&&!display_height);
    cfg="[UI]\nScalePercent=75\n";HOST_CHECK(parse_config(cfg,strlen(cfg),&flags)&&flags==FEATURE_DEFAULT_MASK&&ui_scale_percent==75);
    const char *bad_scale[]={"[UI]\nScalePercent=49\n","[UI]\nScalePercent=101\n","[UI]\nScalePercent=75\nScalePercent=75\n","[UI]\nScalePercent=0.75\n","[UI]\nScalePercent=\n"};
    for(u32 i=0;i<COUNT(bad_scale);i++)HOST_CHECK(!parse_config(bad_scale[i],strlen(bad_scale[i]),&flags)&&ui_scale_percent==75&&flags==FEATURE_DEFAULT_MASK);
    HOST_CHECK(parse_config("",0,&flags)&&ui_scale_percent==100);
    cfg="[Graphics]\nFOVPercent=125\n";HOST_CHECK(parse_config(cfg,strlen(cfg),&flags)&&flags==FEATURE_DEFAULT_MASK&&scene_fov_percent==125);
    const char *bad_fov[]={"[Graphics]\nFOVPercent=74\n","[Graphics]\nFOVPercent=151\n","[Graphics]\nFOVPercent=120\nFOVPercent=120\n","[Graphics]\nFOVPercent=1.2\n"};
    for(u32 i=0;i<COUNT(bad_fov);i++)HOST_CHECK(!parse_config(bad_fov[i],strlen(bad_fov[i]),&flags)&&scene_fov_percent==125);
    HOST_CHECK(parse_config("",0,&flags)&&scene_fov_percent==100);
    flags=123;const char *s="[Features]\r\nUI=0\r\nTurbo=1\r\n";
    HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK&~(1u<<FEATURE_UI)));
    s="\xef\xbb\xbf[features]\n turbo = 0\n UI = 1\n[Graphics]\nUI=0\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK&~(1u<<FEATURE_TURBO)));
    s="[Features]\nUI=0\nUI=1\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK&~(1u<<FEATURE_TURBO)));
    s="[Features]\nUI=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    s="[Features]\nTurbo=\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    s="[Features\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    HOST_CHECK(!parse_config("\0",1,&flags));HOST_CHECK(parse_config("",0,&flags)&&flags==FEATURE_DEFAULT_MASK);s="[Features]\nRenderLifecycle=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_RENDER)));s="[Features]\nUI=0\nTurbo=0\nTimingLifecycle=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==((FEATURE_DEFAULT_MASK&~((1u<<FEATURE_UI)|(1u<<FEATURE_TURBO)))|(1u<<FEATURE_TIMING)));
    s="[Features]\nHighFPS=1\n[HighFPS]\nRenderRate=240\nCameraSmoothing=0\nLODAnimationSmoothing=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_HIGHFPS))&&b_config_rate==240&&b_config_camera&&b_config_lod_pose);
    s="[HighFPS]\nRenderRate=143\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&b_config_rate==240);
    s="[HighFPS]\nRenderRate=120\nRenderRate=180\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&b_config_rate==240);
    s="[HighFPS]\nLODAnimationSmoothing=2\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&b_config_lod_pose);
    HOST_CHECK(parse_config("",0,&flags)&&flags==FEATURE_DEFAULT_MASK&&b_config_rate==120&&b_config_camera&&b_config_lod_pose);
    s="[Features]\nHighPrecisionScene=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|4096));HOST_CHECK(config_effective_features(flags,0)==((FEATURE_DEFAULT_MASK|(1u<<FEATURE_INPUT)|(1u<<FEATURE_RENDER))|4096|32768));HOST_CHECK(config_effective_features(flags,1)==((FEATURE_DEFAULT_MASK|(1u<<FEATURE_INPUT)|(1u<<FEATURE_RENDER))|4096|32768));
    s="[Features]\nHighPrecisionScene=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));s="[Features]\nHighPrecisionScene=1\nHighPrecisionScene=0\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    s="[Features]\nHighPrecisionScene=0\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==FEATURE_DEFAULT_MASK);
    s="[Controller]\nConfirm=1\nCancel=2\nMoveDeadZone=10\nCameraSensitivity=125\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&ca_config.binding[0]==2&&ca_config.binding[1]==1&&ca_config.move_dead==10&&ca_config.sensitivity==125);s="[Controller]\nConfirm=1\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    s="[Features]\nLiveGraphicsTesting=1\nDebugOverlay=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags));
#if defined(PSU_DOF_TEST_STARTUP) && PSU_DOF_TEST_STARTUP
    HOST_CHECK(config_effective_features(flags,0)==(flags|(1u<<FEATURE_INPUT)|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)));
#else
    HOST_CHECK(config_effective_features(flags,0)==((flags&~(1u<<FEATURE_LIVE_GRAPHICS_TEST))|(1u<<FEATURE_INPUT)|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)));
#endif
    HOST_CHECK((config_effective_features(flags,1)&((1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)|(1u<<FEATURE_LIVE_GRAPHICS_TEST)))==((1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)|(1u<<FEATURE_LIVE_GRAPHICS_TEST)));
    s="[Features]\nSDFFont=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&(flags&(1u<<FEATURE_SDF_FONT)));HOST_CHECK(config_effective_features(flags,0)==(flags|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)|(1u<<FEATURE_INPUT)));s="[Features]\nSDFFont=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    s="[Features]\nModernControllers=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==FEATURE_DEFAULT_MASK);HOST_CHECK(config_effective_features(flags,0)==(flags|(1u<<FEATURE_INPUT)|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)));s="[Features]\nModernControllers=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    s="[Features]\nHighFPS=1\n[Display]\nWidth=3840\nHeight=2160\n[UI]\nScalePercent=75\n[HighFPS]\nRenderRate=240\nCameraSmoothing=0\nLODAnimationSmoothing=1\nModelSmoothing=1\nNativePoseAudit=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_RESOLUTION)|(1u<<FEATURE_HIGHFPS))&&display_width==3840&&display_height==2160&&ui_scale_percent==75&&b_config_rate==240&&b_config_camera&&b_config_lod_pose&&b_config_model&&b_config_native&&!b_config_native_audit);
    s="[HighFPS]\nModelSmoothing=1\nModelSmoothing=0\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&b_config_model);
    s="[HighFPS]\nNativePoseSmoothing=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&b_config_native&&b_config_native_smooth&&b_config_model);
    s="[HighFPS]\nNativePoseSmoothing=2\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&b_config_native_smooth);
    s="[Controller]\nConfirm=1\nCancel=2\nMoveDeadZone=10\nCameraSensitivity=125\nRadialMovement=1\nRadialCamera=1\nRumbleStrength=50\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&ca_config.binding[0]==2&&ca_config.binding[1]==1&&ca_config.move_dead==10&&ca_config.sensitivity==125&&ca_config.radial_move&&ca_config.radial_camera&&ca_config.rumble_strength==50);s="[Controller]\nRumbleStrength=101\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));s="[Controller]\nRadialMovement=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));s="[Controller]\nConfirm=1\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    s="[Controller.1234567890abcdef1234567890abcdef.serial.4142]\nRumbleStrength=15\n[Controller.1234567890abcdef1234567890abcdef]\nMoveDeadZone=8\n[Controller]\nCameraDeadZone=12\n";HOST_CHECK(parse_config(s,strlen(s),&flags));{CaIdentity id={0};CaConfig resolved;const char*g="1234567890abcdef1234567890abcdef";HOST_CHECK(ca_guid_parse(g,g+32,&id.guid));ca_identity_serial(&id,"AB");ca_profile_resolve(&ca_profiles,&id,&ca_config,&resolved);HOST_CHECK(resolved.move_dead==8&&resolved.camera_dead==12&&resolved.rumble_strength==15);}s="[Controller.1234567890abcdef1234567890abcdef]\nConfirm=1\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&ca_profiles.first);
    s="[HighFPS]\nLODWorldSmoothing=1\nMaterialUVSmoothing=1\nRenderRate=165\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&b_config_lod_world&&b_config_material&&b_config_rate==165);
    s="[HighFPS]\nMaterialUVSmoothing=2\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&b_config_material);
    s="[HighFPS]\nRenderRate=143\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&b_config_rate==120);
    HOST_CHECK(parse_config("",0,&flags)&&flags==FEATURE_DEFAULT_MASK&&b_config_rate==120&&b_config_camera&&b_config_lod_pose&&b_config_model&&b_config_native&&b_config_native_smooth&&b_config_lod_world&&b_config_material&&b_particle_move&&!b_particle_audit&&!b_config_native_audit);
    s="[Features]\nHighPrecisionPresentation=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|8192));HOST_CHECK(config_effective_features(flags,0)==((FEATURE_DEFAULT_MASK|(1u<<FEATURE_INPUT)|(1u<<FEATURE_RENDER))|8192|32768));
    s="[Features]\nHighPrecisionPresentation=1\nHighPrecisionScene=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|4096|8192));HOST_CHECK(config_effective_features(flags,1)==((FEATURE_DEFAULT_MASK|(1u<<FEATURE_INPUT)|(1u<<FEATURE_RENDER))|4096|8192|32768));
    s="[Features]\nHighPrecisionPresentation=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    s="[Features]\nAnisotropicFiltering=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|16384));HOST_CHECK(config_effective_features(flags,0)==((FEATURE_DEFAULT_MASK|(1u<<FEATURE_INPUT)|(1u<<FEATURE_RENDER))|16384|32768));
    s="[Features]\nAnisotropicFiltering=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags));
    s="[Features]\nAnisotropicFiltering=0\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK&~(1u<<FEATURE_MESH_FILTER)));
    s="[Features]\nAnisotropicFiltering=0\nSceneMSAA=0\nCutoutAA=0\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==((1u<<FEATURE_UI)|(1u<<FEATURE_TURBO)|(1u<<FEATURE_MODERN_CONTROLLER)));HOST_CHECK(config_effective_features(flags,1)==(flags|(1u<<FEATURE_INPUT)));
    s="[Features]\nCutoutAA=1\n[Graphics]\nMSAASamples=4\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&graphics_msaa_samples==4);
    HOST_CHECK(config_effective_features(flags,0)==((FEATURE_DEFAULT_MASK|(1u<<FEATURE_INPUT))|(1u<<FEATURE_CUTOUT_AA)|(1u<<FEATURE_SCENE_MSAA)|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)));
    s="[Graphics]\nMSAASamples=3\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&graphics_msaa_samples==4);
    s="[Graphics]\nMSAASamples=2\nMSAASamples=8\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&graphics_msaa_samples==4);
    HOST_CHECK(parse_config("",0,&flags)&&flags==FEATURE_DEFAULT_MASK&&graphics_msaa_samples==8);
    s="[Features]\nAmbientOcclusion=1\nSoftParticles=1\nDisplayGrade=1\n[Graphics]\nAOPhases=4\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&graphics_ao_phases==4);
    HOST_CHECK((config_effective_features(flags,0)&((1u<<FEATURE_PER_PIXEL)|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)))==((1u<<FEATURE_PER_PIXEL)|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER)));
    HOST_CHECK(!(config_effective_features(1u<<FEATURE_DISPLAY_GRADE,0)&((1u<<FEATURE_SCENE_PRECISION)|(1u<<FEATURE_PRESENT_PRECISION))));
    s="[Graphics]\nAOPhases=3\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&graphics_ao_phases==4);
    HOST_CHECK(parse_config("",0,&flags)&&flags==FEATURE_DEFAULT_MASK&&graphics_ao_phases==2);
    s="[Audio]\nSpeakerCompatibility=1\nEffectsVolume=50\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_AUDIO))&&audio_speaker_compat==1&&audio_effects_volume==50);
    s="[Audio]\nEffectsVolume=101\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&audio_effects_volume==50);
    s="[Audio]\nEffectsVolume=50\nEffectsVolume=70\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&audio_effects_volume==50);
    s="[Audio]\nSpeakerCompatibility=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&audio_speaker_compat==1);
    HOST_CHECK(parse_config("",0,&flags)&&flags==FEATURE_DEFAULT_MASK&&!audio_speaker_compat&&audio_effects_volume==100);
    s="[Features]\nSpatialElevation=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_SPATIAL_ELEVATION)));
    s="[Features]\nSpatialElevation=0\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==FEATURE_DEFAULT_MASK);
    s="[Features]\nSpatialElevation=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&flags==FEATURE_DEFAULT_MASK);
    s="[Features]\nSpatialElevation=1\nSpatialElevation=0\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&flags==FEATURE_DEFAULT_MASK);
    s="[Features]\nAudioDiagnostics=1\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==(FEATURE_DEFAULT_MASK|(1u<<FEATURE_AUDIO_DIAGNOSTICS)));
    s="[Features]\nAudioDiagnostics=0\n";HOST_CHECK(parse_config(s,strlen(s),&flags)&&flags==FEATURE_DEFAULT_MASK);
    s="[Features]\nAudioDiagnostics=2\n";HOST_CHECK(!parse_config(s,strlen(s),&flags)&&flags==FEATURE_DEFAULT_MASK);
    u8 *p=(u8*)0x400ffe;u8 original[6]={1,2,3,4,5,6},b[6]={9,8,7,6,5,4};memcpy(p,original,6);
    reset();plan_feature=1;HOST_CHECK(!stage_patch((u32)(uintptr_t)p,b,6)&&protects==0);HOST_CHECK(match((u32)(uintptr_t)p,original,6));HOST_CHECK(stage_patch((u32)(uintptr_t)p,b,6));HOST_CHECK(!memcmp(p,original,6)&&protects==0);
    plan_feature=2;HOST_CHECK(!stage_patch((u32)(uintptr_t)p+1,b,3)&&conflict_feature==1&&failed_feature==2);HOST_CHECK(!memcmp(p,original,6));
    reset();HOST_CHECK(match((u32)(uintptr_t)p,original,6));HOST_CHECK(stage_patch((u32)(uintptr_t)p,b,6));p[5]=99;HOST_CHECK(commit_plan()==-1&&protects==0);p[5]=6;
    /* An unpatched ABI dependency changed after preparation. No writes. */
    reset();plan_feature=1;HOST_CHECK(match((u32)(uintptr_t)p,original,6));HOST_CHECK(stage_patch((u32)(uintptr_t)p,b,6));
    plan_feature=2;HOST_CHECK(match((u32)(uintptr_t)(p+8),p+8,2));p[8]^=1;
    HOST_CHECK(commit_plan()==-1&&protects==0&&failed_feature==2&&failed_address==(u32)(uintptr_t)(p+8));p[8]^=1;
    /* Cross-feature read/write overlap is rejected independent of registration order. */
    for(u32 order=0;order<2;order++){
        reset();if(order){plan_feature=2;HOST_CHECK(match((u32)(uintptr_t)p,original,6));}
        plan_feature=1;HOST_CHECK(match((u32)(uintptr_t)p,original,6));HOST_CHECK(stage_patch((u32)(uintptr_t)p,b,6));
        if(!order){plan_feature=2;HOST_CHECK(match((u32)(uintptr_t)p,original,6));}
        HOST_CHECK(commit_plan()==-1&&protects==0&&failed_feature==1&&conflict_feature==2);
        HOST_CHECK(plan_diagnostic()->kind==PLAN_DEPENDENCY_CONFLICT&&plan_diagnostic()->reject_mask==(1u<<2));
    }
    reset();plan_feature=1;HOST_CHECK(match((u32)(uintptr_t)p,original,6));HOST_CHECK(stage_patch((u32)(uintptr_t)p,b,6));
    plan_feature=2;HOST_CHECK(match_original((u32)(uintptr_t)p,original,6));HOST_CHECK(plan_validate()==1&&!protects);
    reset();plan_feature=1;HOST_CHECK(match((u32)(uintptr_t)p,original,6));plan_feature=2;
    HOST_CHECK(!match((u32)(uintptr_t)p,b,6)&&plan_diagnostic()->kind==PLAN_SIGNATURE_CONFLICT);
    HOST_CHECK(plan_diagnostic()->reject_mask==6&&!protects);
    /* A dropped structural error cannot be hidden by a successful owner
       or by a later owner selecting a new diagnostic context. */
    reset();plan_select_owner(FEATURE_GRAPHICS);
    HOST_CHECK(!stage_patch((u32)(uintptr_t)p,b,6));
    plan_select_owner(FEATURE_UI);HOST_CHECK(match((u32)(uintptr_t)p,original,6)&&stage_patch((u32)(uintptr_t)p,b,6));
    HOST_CHECK(commit_plan()==-1&&!protects&&!memcmp(p,original,6));
    HOST_CHECK(plan_diagnostic()->kind==PLAN_UNVERIFIED_WRITE&&plan_diagnostic()->owner==FEATURE_GRAPHICS);
    reset();plan_select_owner(FEATURE_UI);
    HOST_CHECK(!match((u32)(uintptr_t)p,b,6)&&plan_diagnostic()->kind==PLAN_SIGNATURE_MISMATCH);
    HOST_CHECK(match((u32)(uintptr_t)p,original,6)&&stage_patch((u32)(uintptr_t)p,b,6)&&plan_validate()==1);
    for(u32 fault=0;fault<5;fault++){
        reset();HOST_CHECK(match((u32)(uintptr_t)p,original,6));HOST_CHECK(stage_patch((u32)(uintptr_t)p,b,6));
        if(fault==1)fail_flush=1;if(fault==2)fail_flush=2;if(fault==3)fail_protect=3;if(fault==4)fail_protect=4;
        int result=commit_plan();HOST_CHECK(result==(fault?-2:1));HOST_CHECK(protection[0]==0x02&&protection[1]==0x20);HOST_CHECK(!memcmp(p,fault?original:b,6));memcpy(p,original,6);
    }
    reset();HOST_CHECK(!match(0xffffffff,b,6));HOST_CHECK(!stage_patch(0x3fffff,b,6));
    puts("config, verification, overlap, stale bytes, page split and rollback PASS");
}
'''
# Compile real feature registration with static data and fake hook destinations.
feature_files = ('features/ui_install.inc', 'features/turbo_install.inc',
                 'features/render_install.inc', 'features/input_install.inc',
                 'features/resolution_install.inc', 'features/highfps_install.inc',
                 'graphics/features/graphics_install.inc', 'features/audio_install.inc', 'features/spatial_install.inc', 'features/audio_diagnostics_install.inc')
graphics_profiles = ('graphics/profiles/aoti_graphics_sites.inc',
                     'graphics/profiles/aoti_readable_buffers.inc',
                     'graphics/profiles/aoti_upload_mirror.inc',
                     'graphics/profiles/aoti_font_sdf.inc',
                     'graphics/profiles/aoti_native_distance.inc',
                     'graphics/profiles/aoti_material_probe.inc',
                     'graphics/features/native_quality_install.inc',
                     'graphics/profiles/aoti_native_quality.inc',
                     'graphics/features/lod_capacity_install.inc',
                     'graphics/profiles/aoti_lod_capacity.inc',
                     'graphics/features/object_effect_capacity.inc', 'profiles/audio_sites.h')
# Discovery supplies synthetic destinations; the compiler reads the actual files.
hook_source = '\n'.join(read(path) for path in feature_files + graphics_profiles + ('features/ui_trace_install.inc',))
hooks=sorted(set(re.findall(r'\b(?:hook_\w+|gd_\w+|gr_dispatch|fw_load_texture(?:_ex)?)\b',hook_source)))
stubs='\n'.join(f'#define {h} 0x{0x20000000+i*0x100:08x}' for i,h in enumerate(hooks))
stubs+='\nstatic const char* hook_name(u32 addr){switch(addr){'+''.join(f'case {h}:return "{h}";' for h in hooks)+'default:return "unknown";}}\n'
parts=includes('modules/profile_config.inc')
for file,names in [('modules/geometry_policy.inc',['creation_input_returns','menu_outer','menu_direct']),('modules/owner_scope.inc',['selectable_text_classes','message_classes']),('modules/font_queue.inc',['glyph_sites','wrapper_returns']),('modules/world_marker.inc',['world_marker_calls'])]:
    s=read(file)
    for name in names:parts+='\n'+u32_array_declaration(s,name)+'\n'
for file,start,end in [('modules/owner_scope.inc','static u32 selectable_text_method','static int choice_transform'),('modules/geometry_policy.inc','static int bubble_site','static int bubble_vtable')]:
    s=read(file);parts+='\n'+declaration_range(s,start,end)+'\n'
parts+='\nstatic u32 real_draw=PSU_DRAW_2D_VERTICES,g_draw_root=PSU_CSD_DRAW_PROJECT,glyph_target=PSU_FONT_ENQUEUE,world_marker_target=PSU_WORLD_MARKER_METHOD,levelup_anchor_target=PSU_CREATE_ANCHOR_TARGET;\n'
# Legacy v0.36 installation logic retained only in external reference when generating parity evidence.
legacy=''
if '--baseline' in sys.argv:
    root=Path(sys.argv[sys.argv.index('--baseline')+1]);old=(root/'modules/installer.inc').read_text();old=old[old.index('static int patch_call('):]
    old=old.replace('patch_call(', 'legacy_call(').replace('patch_menu_tail(', 'legacy_menu_tail(').replace('static int install(void)','static int legacy_install(void)')
    old=old.replace('write_patch(', 'legacy_write(')
    legacy=r'''
static u8 *legacy_image;static unsigned legacy_count;
static int legacy_write(u32 site,const u8 *bytes,u32 length){legacy_count++;memcpy((void*)(uintptr_t)site,bytes,length);return 1;}
'''+old
    # Legacy install preflights with our match, and uses its own writes on the mapped image.
    legacy+='\n#define HAVE_LEGACY 1\n'
extra=r'''
/* Check required/allowed owners, not the size of a historical implementation.
   The mapped-executable, signature, exact native-edge and rollback checks
   below remain the evidence for specific current adapters. */
static u32 base_owners(void)
{
    u32 mask = enabled_features & ((1u<<FEATURE_UI)|(1u<<FEATURE_TURBO)|
        (1u<<FEATURE_RENDER)|(1u<<FEATURE_INPUT)|(1u<<FEATURE_RESOLUTION)|
        (1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_GRAPHICS));
    if (feature_enabled(FEATURE_TIMING))
        mask |= 1u<<FEATURE_TURBO;
    if (scene_camera_installed)
        mask |= 1u<<FEATURE_UI;
    return mask;
}
static void assert_plan_owners(u32 required, u32 optional)
{
    u32 actual=0;
    for(u32 i=0;i<plan_count;i++){
        HOST_CHECK(plan[i].feature<32);
        actual |= 1u<<plan[i].feature;
    }
    HOST_CHECK((actual&required)==required);
    HOST_CHECK(!(actual&~(required|optional)));
}
#ifdef PSU_BUILD_GATE
static void gate_case(void* p,const u8* original,u32 request,int overlay)
{
    memcpy(p,original,0xab0000);reset();enabled_features=request;
    int result=install_with_config(config_effective_features,overlay);
    const PlanDiagnostic* d=plan_diagnostic();
    if(result!=1){
        fprintf(stderr,"BUILD GATE FAILED: request=%08x overlay=%d reason=%s owner=%u range=%08x+%u other=%u range=%08x+%u\n",
            request,overlay,plan_error_name(d->kind),d->owner,d->address,d->length,d->other_owner,d->other_address,d->other_length);
        abort();
    }
    HOST_CHECK(active_executable==PSU_EXEC_AOTI_OFFLINE&&!install_rejected_owners&&install_attempts==1);
    HOST_CHECK(enabled_features==config_effective_features(request,overlay));
    HOST_CHECK(d->kind==PLAN_OK);
}
static int gate_matrix(void* p,const u8* original)
{
    const u32 ids[]={PSU_GATE_FEATURE_IDS};
    u32 all=0,requested,cases=0;char ini[FEATURE_CONFIG_CAP+1];
    FILE* cfg=fopen("psu-fix.ini","rb");HOST_CHECK(cfg);
    u32 len=(u32)fread(ini,1,sizeof(ini),cfg);HOST_CHECK(feof(cfg));fclose(cfg);
    HOST_CHECK(parse_config(ini,len,&requested));
    for(u32 j=0;j<COUNT(ids);++j)all|=1u<<ids[j];
    for(int overlay=0;overlay<=1;++overlay){
        gate_case(p,original,requested,overlay);++cases;
    }
    /* Valid non-neutral knobs exercise the otherwise dormant native writes. */
    display_width=2560;display_height=1440;ui_scale_percent=75;scene_fov_percent=100;
    audio_speaker_compat=1;audio_effects_volume=50;graphics_distance_scale=200;graphics_dof_scale=150;
    graphics_low_detail_limit=64;graphics_high_detail_limit=88;graphics_model_capacity=120;graphics_object_effect_capacity=512;
    b_config_visual_defaults();
    for(int overlay=0;overlay<=1;++overlay){
        gate_case(p,original,0,overlay);gate_case(p,original,all,overlay);cases+=2;
        for(u32 j=0;j<COUNT(ids);++j){
            gate_case(p,original,1u<<ids[j],overlay);gate_case(p,original,all&~(1u<<ids[j]),overlay);cases+=2;
            for(u32 k=j+1;k<COUNT(ids);++k){gate_case(p,original,(1u<<ids[j])|(1u<<ids[k]),overlay);++cases;}
        }
        display_width=3440;display_height=1440;scene_fov_percent=125;
        gate_case(p,original,all,overlay);++cases;
        display_width=2560;display_height=1440;scene_fov_percent=100;
    }
    /* The combined native UI/DoF signature is split between the owners.
       Test the actual disputed wrapper with both UI-enabled/disabled cases. */
    for(int ui=0;ui<=1;++ui){
        u32 req=(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST)|(ui?(1u<<FEATURE_UI):0);
        gate_case(p,original,req,1);++cases;
        for(u32 byte=0;byte<37;++byte){
            memcpy(p,original,0xab0000);reset();enabled_features=req;
            *(u8*)(uintptr_t)(0x554190u+byte)^=1;
            HOST_CHECK(install_with_config(config_effective_features,1)==-1&&!protects);
            HOST_CHECK(plan_diagnostic()->kind==PLAN_SIGNATURE_MISMATCH&&plan_diagnostic()->address==0x554190u+byte);
        }
    }
    puts("DoF/UI combined native guard: 74 one-byte mutations rejected before writes");
    printf("BUILD GATE PASS: %u strict combined native plans; original executable copied privately, no native execution\n",cases);
    return 0;
}
#endif
int main(int argc,char**argv){
    void *p=host_image_map((void*)0x400000,0xab0000);HOST_CHECK(p==(void*)0x400000);unit();
    if(argc<2){
#ifdef PSU_BUILD_GATE
        return 2;
#else
        return 0;
#endif
    }
    FILE *f=fopen(argv[1],"rb");HOST_CHECK(f);HOST_CHECK(fread(p,1,0xab0000,f)==0xab0000);fclose(f);
    u8 *original=malloc(0xab0000),*full=malloc(0xab0000);HOST_CHECK(original&&full);memcpy(original,p,0xab0000);
#ifdef PSU_BUILD_GATE
    return gate_matrix(p,original);
#endif
    for(u32 mask=0;mask<=62;mask+=2){
        memcpy(p,original,0xab0000);reset();enabled_features=mask;
        int r=install();if(r!=1){fprintf(stderr,"mask %u install=%d feature=%u address=%08x count=%u conflict=%u\n",mask,r,failed_feature,failed_address,plan_count,conflict_feature);return 1;}
        printf("features=%u planned=%u, verified=%u\n",mask,plan_count,verified_count);
        if(mask==0)HOST_CHECK(plan_count==0&&!memcmp(p,original,0xab0000));
        if(mask==4||mask==16||mask==20){HOST_CHECK(plan_count==1&&plan[0].site==PSU_TURBO_SITE);}
        assert_plan_owners(base_owners(),0);
        if(mask&8){for(u32 i=0;i<plan_count;i++){PlannedPatch*q=&plan[i];if(q->feature!=3)continue;u32 off=q->length==17?6:0,dest;HOST_CHECK(q->replacement[off]==0xe8);memcpy(&dest,q->replacement+off+1,4);dest+=q->site+off+5;HOST_CHECK(!strncmp(hook_name(dest),"hook_render_",12));if(off){u32 glob;memcpy(&glob,q->replacement+2,4);HOST_CHECK(q->replacement[0]==0xff&&q->replacement[1]==0x35&&glob==(q->site==PSU_RENDER_CREATE_SITE?PSU_RENDER_FACTORY_PTR:PSU_RENDER_DEVICE_PTR));}for(u32 j=off+5;j<q->length;j++)HOST_CHECK(q->replacement[j]==0x90);}}
        if(mask&32){for(u32 i=0;i<plan_count;i++){PlannedPatch*q=&plan[i];if(q->feature!=5)continue;u32 off=0,dest;while(off<q->length&&q->replacement[off]!=0xe8)off++;HOST_CHECK(off+5<=q->length);memcpy(&dest,q->replacement+off+1,4);dest+=q->site+off+5;HOST_CHECK(!strncmp(hook_name(dest),"hook_input_",11));for(u32 j=off+5;j<q->length;j++)HOST_CHECK(q->replacement[j]==0x90);}}
        if(mask==6){memcpy(full,p,0xab0000);}
        if(mask==6||mask==62){
            if((mask==6&&argc>2)||(mask==62&&argc>3)){FILE *csv=fopen(argv[mask==6?2:3],"w");HOST_CHECK(csv);fprintf(csv,"feature,va,length,original_hex,replacement_kind,hook\n");
                for(u32 i=0;i<plan_count;i++){PlannedPatch *q=&plan[i];u32 dest=0;const char *kind="bytes";
                    if(q->length>=5&&(q->replacement[0]==0xe8||q->replacement[0]==0xe9)){memcpy(&dest,q->replacement+1,4);dest+=q->site+5;kind=q->replacement[0]==0xe8?"call":"jump";}else if(q->feature==5){u32 off=0;while(off<q->length&&q->replacement[off]!=0xe8)off++;HOST_CHECK(off+5<=q->length);memcpy(&dest,q->replacement+off+1,4);dest+=q->site+off+5;kind="native-call";}else if(q->feature==3&&q->length==17){memcpy(&dest,q->replacement+7,4);dest+=q->site+11;kind="push-call";}else if(q->length==4){memcpy(&dest,q->replacement,4);kind="pointer";}
                    fprintf(csv,"%s,0x%08X,%u,",q->feature==1?"ui":q->feature==2?"turbo":q->feature==3?"render_lifecycle":"input_lifecycle",q->site,q->length);
                    for(u32 j=0;j<q->length;j++)fprintf(csv,"%02X",q->expected[j]);
                    fprintf(csv,",%s,%s\n",kind,hook_name(dest));}fclose(csv);}
        }
    }
    /* Exercise the actual public preview profile before the explicit combined stress fixture. */
    {char ini[FEATURE_CONFIG_CAP+1];FILE *cfg=fopen("psu-fix.ini","rb");HOST_CHECK(cfg);u32 len=(u32)fread(ini,1,sizeof(ini),cfg);HOST_CHECK(feof(cfg));fclose(cfg);u32 requested;
     HOST_CHECK(parse_config(ini,len,&requested)&&requested==FEATURE_DEFAULT_MASK);
     for(int frontend=0;frontend<=1;frontend++){memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested,frontend);HOST_CHECK(install()==1);printf("Shipped public profile frontend=%d: %u writes, %u verified spans PASS\n",frontend,plan_count,verified_count);}
    }
    /* Keep the old maintainer stress profile independent of release defaults. */
    {char ini[FEATURE_CONFIG_CAP+1];FILE *cfg=fopen("tests/fixtures/combined-testing.ini","rb");HOST_CHECK(cfg);u32 len=(u32)fread(ini,1,sizeof(ini),cfg);HOST_CHECK(feof(cfg));fclose(cfg);u32 requested;
     HOST_CHECK(parse_config(ini,len,&requested));
     u32 required=(GRAPHICS_POLICY_MASK&~(1u<<FEATURE_GRAPHICS_CAPTURE))|(1u<<FEATURE_PRESENT_PRECISION)|(1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_MODERN_CONTROLLER)|(1u<<FEATURE_UI)|(1u<<FEATURE_TURBO)|(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST);
     HOST_CHECK((requested&(1u<<FEATURE_AUDIO))&&(requested&(1u<<FEATURE_SPATIAL_ELEVATION))&&audio_speaker_compat==1&&audio_effects_volume==100);
     HOST_CHECK((requested&required)==required&&!(requested&(1u<<FEATURE_GRAPHICS_CAPTURE))&&ca_valid(&ca_config));
     HOST_CHECK((requested&((1u<<FEATURE_EXTENDED_DETAIL)|(1u<<FEATURE_EXTENDED_LOD)))==((1u<<FEATURE_EXTENDED_DETAIL)|(1u<<FEATURE_EXTENDED_LOD))&&graphics_model_capacity==100);
     for(int frontend=0;frontend<=1;frontend++){memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested,frontend);HOST_CHECK(install()==1);printf("Shipped all-active profile frontend=%d: %u writes, %u verified spans PASS\n",frontend,plan_count,verified_count);
       memcpy(p,original,0xab0000);reset();fail_flush=5;HOST_CHECK(install()==-2&&!memcmp(p,original,0xab0000));}
     /* The DoF wrapper is longer than PATCH_MAX_BYTES; verify both spans.
        Every changed signature byte must reject the combined startup plan. */
     for(u32 byte=0;byte<37;byte++){
         memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested,1);
         *(u8*)(uintptr_t)(0x554190u+byte)^=1;
         HOST_CHECK(install()==-1&&protects==0&&failed_address==0x554190u+byte);
     }
     puts("DoF wrapper split-span signature rejection (37 bytes) PASS");
    }
    {u32 requested=6u|(1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST);
     audio_speaker_compat=0;audio_effects_volume=100;
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested,1);HOST_CHECK(install()==1);u32 base_count=plan_count;
     for(u32 spatial=0;spatial<2;spatial++)for(u32 speaker=0;speaker<2;speaker++)for(u32 gain=0;gain<=100;gain+=50){
         memcpy(p,original,0xab0000);reset();audio_speaker_compat=speaker;audio_effects_volume=gain;
         enabled_features=config_effective_features(requested|((speaker||gain!=100)?(1u<<FEATURE_AUDIO):0)|(spatial?(1u<<FEATURE_SPATIAL_ELEVATION):0),1);
         HOST_CHECK(install()==1&&plan_count==base_count+speaker+(gain==100?0:9)+4*spatial);
     }
     audio_speaker_compat=0;audio_effects_volume=100;
     puts("Twelve combined audio/spatial/replay/graphics plans PASS");}
    {u32 requested=6u|(1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST);
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested,1);HOST_CHECK(install()==1);u32 base_count=plan_count;
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested|(1u<<FEATURE_SPATIAL_ELEVATION),1);
     HOST_CHECK(install()==1&&plan_count==base_count+4);
     HOST_CHECK(plan[plan_count-4].site==PSU_SPATIAL_SUBMIT&&plan[plan_count-1].site==PSU_PERSIST_TICK_SITE);
     for(unsigned i=plan_count-4;i<plan_count;++i)HOST_CHECK(plan[i].feature==FEATURE_SPATIAL_ELEVATION);
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(1u<<FEATURE_SPATIAL_ELEVATION,0);HOST_CHECK(install()==1&&plan_count==4);
     memcpy(p,original,0xab0000);reset();((u8*)(uintptr_t)PSU_SPATIAL_SUBMIT)[0]^=1;HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_SPATIAL_ELEVATION);
     memcpy(p,original,0xab0000);reset();fail_flush=1;HOST_CHECK(install()==-2&&!memcmp(p,original,0xab0000));
     puts("Spatial elevation standalone, combined, signature and rollback PASS");}
    {u32 requested=6u|(1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST)|(1u<<FEATURE_SPATIAL_ELEVATION);
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested,1);HOST_CHECK(install()==1);u32 base_count=plan_count;
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested|(1u<<FEATURE_AUDIO_DIAGNOSTICS),1);
     HOST_CHECK(install()==1&&plan_count==base_count+3);
     puts("Combined spatial/backend diagnostic plan PASS");}
    /* Linked debug prepares the existing optional radar adapter even at 100%.
       Lean debug remains inert. */
    for(u32 mask=64;mask<=126;mask+=2)for(int supported=0;supported<=1;supported++){
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(mask,supported);
        HOST_CHECK(install()==1);
        assert_plan_owners(base_owners(),0);
    }
    puts("64 debug-request/dependency mapped plans PASS");
    /* All original feature combinations with a resolution override. */
    for(u32 mask=0;mask<=126;mask+=2){
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(mask,1)|(1u<<FEATURE_RESOLUTION);
        display_width=2560;display_height=1440;HOST_CHECK(install()==1);
        assert_plan_owners(base_owners(),0);
        HOST_CHECK(!memcmp((void*)PSU_RESOLUTION_TABLE,original+PSU_RESOLUTION_TABLE-0x400000,40));
        HOST_CHECK(*(u32*)(PSU_RESOLUTION_TABLE+40)==2560&&*(u32*)(PSU_RESOLUTION_TABLE+44)==1440);
        u32 resolution_patches=0;
        for(u32 pi=0;pi<plan_count;pi++)if(plan[pi].feature==FEATURE_RESOLUTION){
            HOST_CHECK(plan[pi].site==PSU_RESOLUTION_TABLE+40&&plan[pi].length==8);resolution_patches++;
        }
        HOST_CHECK(resolution_patches==1);
    }
    memcpy(p,original,0xab0000);reset();enabled_features=128;fail_flush=1;HOST_CHECK(install()==-2&&!memcmp(p,original,0xab0000));
    for(u32 i=0;i<48;i++){
        memcpy(p,original,0xab0000);reset();enabled_features=128;u8 *byte=(u8*)PSU_RESOLUTION_TABLE+i;*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&*byte==(original[PSU_RESOLUTION_TABLE-0x400000+i]^1));
    }
    for(u32 i=0;i<2;i++){
        memcpy(p,original,0xab0000);reset();enabled_features=128;u8 *byte=(u8*)(i?PSU_RESOLUTION_DEVICE_READ:PSU_RESOLUTION_WINDOW_READ);*byte^=1;
        HOST_CHECK(install()==-1&&protects==0);
    }
    puts("64 resolution combinations, 50 signature mutations and rollback PASS");
    const u32 cursor_guards[]={PSU_CHOICE_CURSOR_BIND_SITE,PSU_CHOICE_CURSOR_CREATE_STORE,PSU_CURSOR_DRAW_METHOD,PSU_CURSOR_VTABLE+0x10,PSU_CURSOR_DRAW_SITE};
    for(u32 i=0;i<COUNT(cursor_guards);i++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;u8 *byte=(u8*)cursor_guards[i];*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&*byte==(original[cursor_guards[i]-0x400000]^1));
    }
    puts("5 tutorial cursor native dependency mutation guards PASS");
    const u32 script_anchor_guards[]={PSU_VA_8B85F4+0x54,PSU_SCRIPT_SELECT_ANCHOR_TABLE,PSU_SCRIPT_SELECT_CREATE_VTABLES_SITE,PSU_SCRIPT_SELECT_SETTER_SITE,PSU_SCRIPT_SELECT_ORIGIN_STORE_SITE,PSU_SCRIPT_SELECT_ANCHOR_DISPATCH_SITE,PSU_SCRIPT_SELECT_ANCHOR_ZERO_SITE,PSU_SCRIPT_SELECT_CAST_ARGS_SITE,PSU_SCRIPT_SELECT_DIALOG_POSITION_SITE};
    for(u32 i=0;i<COUNT(script_anchor_guards);i++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;u8 *byte=(u8*)script_anchor_guards[i];*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&*byte==(original[script_anchor_guards[i]-0x400000]^1));
    }
    puts("9 script selector position dependency mutation guards PASS");
    const u32 subtitle_guards[]={PSU_SUBTITLE_VTABLE+8,0x9099a0,PSU_SUBTITLE_MEASURE_CLEANUP_SITE,PSU_SUBTITLE_CAST_LAYOUT_POP_SITE,PSU_SUBTITLE_CAST_ARGS_SITE,PSU_SUBTITLE_MEASURE_SITE,PSU_SUBTITLE_CENTRE_SITE,PSU_SUBTITLE_LAYOUT_XY_SITE,PSU_SUBTITLE_LAYOUT_CALL_SITE,PSU_SUBTITLE_WRAPPER_ENTRY_SITE,PSU_SUBTITLE_WRAPPER_ARGS_SITE};
    for(u32 i=0;i<COUNT(subtitle_guards);i++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;u8 *byte=(u8*)subtitle_guards[i];*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&*byte==(original[subtitle_guards[i]-0x400000]^1));
    }
    puts("11 subtitle frame dependency mutation guards PASS");
    const struct {u32 va,length;} project_lifetime_guards[]={
        {PSU_CSD_PROJECT_VTABLE,4},
        {PSU_CSD_LIFETIME_DELETE,sizeof((u8[])PSU_CSD_LIFETIME_DELETE_SIG)},
        {PSU_CSD_LIFETIME_DELETE_RETURN,sizeof((u8[])PSU_CSD_LIFETIME_DELETE_RETURN_SIG)},
        {PSU_CSD_LIFETIME_BODY,sizeof((u8[])PSU_CSD_LIFETIME_BODY_SIG)},
        {PSU_CSD_LIFETIME_BODY_RETURN,sizeof((u8[])PSU_CSD_LIFETIME_BODY_RETURN_SIG)},
        {PSU_CSD_LIFETIME_CONSTRUCTOR,sizeof((u8[])PSU_CSD_LIFETIME_CONSTRUCTOR_SIG)},
        {PSU_CSD_LIFETIME_ALLOCATE,sizeof((u8[])PSU_CSD_LIFETIME_ALLOCATE_SIG)},
        {PSU_CSD_LIFETIME_PUBLISH,sizeof((u8[])PSU_CSD_LIFETIME_PUBLISH_SIG)},
        {PSU_CSD_LIFETIME_WRAPPER_RELEASE,sizeof((u8[])PSU_CSD_LIFETIME_WRAPPER_RELEASE_SIG)},
    };
    for(u32 i=0;i<COUNT(project_lifetime_guards);i++)for(u32 j=0;j<project_lifetime_guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;
        u8 *byte=(u8*)(uintptr_t)(project_lifetime_guards[i].va+j);*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);
        *byte^=1;HOST_CHECK(!memcmp(p,original,0xab0000));
    }
    const struct {u32 va,length;} status_icon_guards[]={
        {PSU_ITEM_STATUS_VTABLE+0x158,4},{PSU_EQUIP_STATUS_VTABLE+0x158,4},
        {PSU_STATUS_ICON_ITEM_SLOT_A,sizeof((u8[])PSU_STATUS_ICON_ITEM_SLOT_A_SIG)},
        {PSU_STATUS_ICON_ITEM_SLOT_B,sizeof((u8[])PSU_STATUS_ICON_ITEM_SLOT_B_SIG)},
        {PSU_STATUS_ICON_ITEM_SLOT_C,sizeof((u8[])PSU_STATUS_ICON_ITEM_SLOT_C_SIG)},
        {PSU_STATUS_ICON_ITEM_SLOT_D,sizeof((u8[])PSU_STATUS_ICON_ITEM_SLOT_D_SIG)},
        {PSU_STATUS_ICON_ITEM_ELEMENT,sizeof((u8[])PSU_STATUS_ICON_ITEM_ELEMENT_SIG)},
        {PSU_STATUS_ICON_ELEMENT_TABLE_PART_1,sizeof((u8[])PSU_STATUS_ICON_ELEMENT_TABLE_PART_1_SIG)},
        {PSU_STATUS_ICON_ELEMENT_TABLE_PART_2,sizeof((u8[])PSU_STATUS_ICON_ELEMENT_TABLE_PART_2_SIG)},
        {PSU_STATUS_ICON_ELEMENT_TABLE_PART_3,sizeof((u8[])PSU_STATUS_ICON_ELEMENT_TABLE_PART_3_SIG)},
        {PSU_STATUS_ICON_EQUIP_SLOT_TABLE_PART_1,sizeof((u8[])PSU_STATUS_ICON_EQUIP_SLOT_TABLE_PART_1_SIG)},
        {PSU_STATUS_ICON_EQUIP_SLOT_TABLE_PART_2,sizeof((u8[])PSU_STATUS_ICON_EQUIP_SLOT_TABLE_PART_2_SIG)},
        {PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_1,sizeof((u8[])PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_1_SIG)},
        {PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_2,sizeof((u8[])PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_2_SIG)},
        {PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_3,sizeof((u8[])PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_3_SIG)},
        {PSU_STATUS_ICON_EQUIP_SLOT_EXTRA,sizeof((u8[])PSU_STATUS_ICON_EQUIP_SLOT_EXTRA_SIG)},
        {PSU_STATUS_ICON_EQUIP_ATTRIBUTE,sizeof((u8[])PSU_STATUS_ICON_EQUIP_ATTRIBUTE_SIG)},
        {PSU_STATUS_ICON_EQUIP_ATTRIBUTE_APPEND,sizeof((u8[])PSU_STATUS_ICON_EQUIP_ATTRIBUTE_APPEND_SIG)},
        {PSU_STATUS_ICON_COLOR_ID_PART_1,sizeof((u8[])PSU_STATUS_ICON_COLOR_ID_PART_1_SIG)},
        {PSU_STATUS_ICON_COLOR_ID_PART_2,sizeof((u8[])PSU_STATUS_ICON_COLOR_ID_PART_2_SIG)},
        {PSU_STATUS_ICON_COLOR_APPEND_A_PART_1,sizeof((u8[])PSU_STATUS_ICON_COLOR_APPEND_A_PART_1_SIG)},
        {PSU_STATUS_ICON_COLOR_APPEND_A_PART_2,sizeof((u8[])PSU_STATUS_ICON_COLOR_APPEND_A_PART_2_SIG)},
        {PSU_STATUS_ICON_COLOR_APPEND_B_PART_1,sizeof((u8[])PSU_STATUS_ICON_COLOR_APPEND_B_PART_1_SIG)},
        {PSU_STATUS_ICON_COLOR_APPEND_B_PART_2,sizeof((u8[])PSU_STATUS_ICON_COLOR_APPEND_B_PART_2_SIG)},
        {PSU_STATUS_ICON_STAT_TABLE_PART_1,sizeof((u8[])PSU_STATUS_ICON_STAT_TABLE_PART_1_SIG)},
        {PSU_STATUS_ICON_STAT_TABLE_PART_2,sizeof((u8[])PSU_STATUS_ICON_STAT_TABLE_PART_2_SIG)},
        {PSU_STATUS_ICON_STAT_PICK_PART_1,sizeof((u8[])PSU_STATUS_ICON_STAT_PICK_PART_1_SIG)},
        {PSU_STATUS_ICON_STAT_PICK_PART_2,sizeof((u8[])PSU_STATUS_ICON_STAT_PICK_PART_2_SIG)},
        {PSU_STATUS_ICON_STAT_COMPARE_A,sizeof((u8[])PSU_STATUS_ICON_STAT_COMPARE_A_SIG)},
        {PSU_STATUS_ICON_STAT_COMPARE_B,sizeof((u8[])PSU_STATUS_ICON_STAT_COMPARE_B_SIG)},
        {PSU_STATUS_ICON_STAT_COMPARE_COPY_PART_1,sizeof((u8[])PSU_STATUS_ICON_STAT_COMPARE_COPY_PART_1_SIG)},
        {PSU_STATUS_ICON_STAT_COMPARE_COPY_PART_2,sizeof((u8[])PSU_STATUS_ICON_STAT_COMPARE_COPY_PART_2_SIG)},
        {0x5b339a,5},
        {0x5b0faa,5},
        {0x5b0fd0,5},
        {0x5b0f97,5},
        {0x5b0ff5,5},
        {0x5b33b6,5},
        {0x5b33a8,5},
        {0x5b0fe3,5},
        {0x5b36cd,5},
        {0x5b35e7,5},
        {0x5b2358,5},
        {0x5b1c4c,5},
        {PSU_STATUS_ICON_DISPATCH,sizeof((u8[])PSU_STATUS_ICON_DISPATCH_SIG)},
        {PSU_STATUS_ICON_ITEM_ENTRY,sizeof((u8[])PSU_STATUS_ICON_ITEM_ENTRY_SIG)},
        {PSU_STATUS_ICON_ITEM_ORIGIN,sizeof((u8[])PSU_STATUS_ICON_ITEM_ORIGIN_SIG)},
        {PSU_STATUS_ICON_ITEM_CALL,sizeof((u8[])PSU_STATUS_ICON_ITEM_CALL_SIG)},
        {PSU_STATUS_ICON_EQUIP_ENTRY,sizeof((u8[])PSU_STATUS_ICON_EQUIP_ENTRY_SIG)},
        {PSU_STATUS_ICON_EQUIP_ORIGIN,sizeof((u8[])PSU_STATUS_ICON_EQUIP_ORIGIN_SIG)},
        {PSU_STATUS_ICON_EQUIP_CALL,sizeof((u8[])PSU_STATUS_ICON_EQUIP_CALL_SIG)},
        {PSU_STATUS_ICON_STAR_ENTRY,sizeof((u8[])PSU_STATUS_ICON_STAR_ENTRY_SIG)},
        {PSU_STATUS_ICON_STAR_COPY,sizeof((u8[])PSU_STATUS_ICON_STAR_COPY_SIG)},
        {PSU_STATUS_ICON_STAR_LOOP,sizeof((u8[])PSU_STATUS_ICON_STAR_LOOP_SIG)},
        {PSU_STATUS_ICON_LOW_ATLAS,sizeof((u8[])PSU_STATUS_ICON_LOW_ATLAS_SIG)},
        {PSU_STATUS_ICON_PITCH,sizeof((u8[])PSU_STATUS_ICON_PITCH_SIG)},
        {PSU_STATUS_ICON_CLIP,sizeof((u8[])PSU_STATUS_ICON_CLIP_SIG)},
    };
    u32 status_icon_mutations=0;
    for(u32 i=0;i<COUNT(status_icon_guards);i++)for(u32 j=0;j<status_icon_guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;
        u8 *byte=(u8*)(uintptr_t)(status_icon_guards[i].va+j);*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);
        *byte^=1;HOST_CHECK(!memcmp(p,original,0xab0000));status_icon_mutations++;
    }
    printf("%u status icon dependency-byte mutations fail closed PASS\n",status_icon_mutations);
    {static const struct {u32 va,n;u8 bytes[32];} guards[]=PSU_EXTRA_STATUS_GUARDS;
     u32 mutations=0;
     for(u32 i=0;i<COUNT(guards);i++)for(u32 j=0;j<guards[i].n;j++){
         memcpy(p,original,0xab0000);reset();enabled_features=6;
         u8 *byte=(u8*)(uintptr_t)(guards[i].va+j);*byte^=1;
         HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));++mutations;
         reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_extra_status()&&stage_status_text_dispatch()&&patch_menu_tail());
         *byte^=1;HOST_CHECK(commit_plan()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));
     }
     for(u32 i=1;i<=2;i++)for(u32 mode=0;mode<3;mode++){
         memcpy(p,original,0xab0000);reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_extra_status()&&stage_status_text_dispatch()&&patch_menu_tail());
         if(mode==0)fail_protect=2*i-1;else if(mode==1)fail_flush=i;else fail_protect=2*i;
         HOST_CHECK(commit_plan()==-2&&!journal_count&&!memcmp(p,original,0xab0000));
         for(u32 j=0;j<COUNT(protection);j++)HOST_CHECK(protection[j]==(j&1?0x20:0x02));
     }
     printf("%u extra status dependency mutations (preflight and late), six rollback faults PASS\n",mutations);}
    {static const struct {u32 va,n;u8 bytes[32];} guards[]=PSU_COMPARE_GUARDS;
     u32 mutations=0;
     for(u32 i=0;i<COUNT(guards);i++)for(u32 j=0;j<guards[i].n;j++){
         memcpy(p,original,0xab0000);reset();enabled_features=6;
         u8 *byte=(u8*)(uintptr_t)(guards[i].va+j);*byte^=1;
         HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));++mutations;
         reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_compare()&&stage_compare());
         *byte^=1;HOST_CHECK(commit_plan()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));
     }
     for(u32 mode=0;mode<3;mode++){
         memcpy(p,original,0xab0000);reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_compare()&&stage_compare());
         if(mode==0)fail_protect=1;else if(mode==1)fail_flush=1;else fail_protect=2;
         HOST_CHECK(commit_plan()==-2&&!journal_count&&!memcmp(p,original,0xab0000));
         for(u32 j=0;j<COUNT(protection);j++)HOST_CHECK(protection[j]==(j&1?0x20:0x02));
     }
     printf("%u compare dependency mutations (preflight and late), three rollback faults PASS\n",mutations);}
    {static const struct {u32 va,n;u8 bytes[32];} guards[]=PSU_JOB_STATUS_GUARDS;
     u32 mutations=0;
     for(u32 i=0;i<COUNT(guards);i++)for(u32 j=0;j<guards[i].n;j++){
         memcpy(p,original,0xab0000);reset();enabled_features=6;
         u8 *byte=(u8*)(uintptr_t)(guards[i].va+j);*byte^=1;
         HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));++mutations;
         reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_job_status()&&stage_status_text_dispatch()&&patch_menu_tail());
         *byte^=1;HOST_CHECK(commit_plan()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));
     }
     for(u32 i=1;i<=2;i++)for(u32 mode=0;mode<3;mode++){
         memcpy(p,original,0xab0000);reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_job_status()&&stage_status_text_dispatch()&&patch_menu_tail());
         if(mode==0)fail_protect=2*i-1;else if(mode==1)fail_flush=i;else fail_protect=2*i;
         HOST_CHECK(commit_plan()==-2&&!journal_count&&!memcmp(p,original,0xab0000));
         for(u32 j=0;j<COUNT(protection);j++)HOST_CHECK(protection[j]==(j&1?0x20:0x02));
     }
     printf("%u job status dependency mutations (preflight and late), six rollback faults PASS\n",mutations);}
    {static const struct {u32 va,n;u8 bytes[32];} guards[]=PSU_AUX_STATUS_GUARDS;
     u32 mutations=0;
     for(u32 i=0;i<COUNT(guards);i++)for(u32 j=0;j<guards[i].n;j++){
         memcpy(p,original,0xab0000);reset();enabled_features=6;
         u8 *byte=(u8*)(uintptr_t)(guards[i].va+j);*byte^=1;
         HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));++mutations;
         reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_aux_status()&&stage_aux_status());
         *byte^=1;HOST_CHECK(commit_plan()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));
     }
     for(u32 i=1;i<=5;i++)for(u32 mode=0;mode<3;mode++){
         memcpy(p,original,0xab0000);reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_aux_status()&&stage_aux_status());
         if(mode==0)fail_protect=2*i-1;else if(mode==1)fail_flush=i;else fail_protect=2*i;
         HOST_CHECK(commit_plan()==-2&&!journal_count&&!memcmp(p,original,0xab0000));
         for(u32 j=0;j<COUNT(protection);j++)HOST_CHECK(protection[j]==(j&1?0x20:0x02));
     }
     printf("%u aux status dependency mutations (preflight and late), 15 rollback faults PASS\n",mutations);}
    const u32 status_guards[]={PSU_STATUS_TEXT_DISPATCH,PSU_ITEM_STATUS_TEXT,PSU_EQUIP_STATUS_TEXT,PSU_VA_5B3D7C-5,
        PSU_ITEM_STATUS_VTABLE+4,PSU_ITEM_STATUS_VTABLE+8,PSU_ITEM_STATUS_VTABLE+0x10,PSU_ITEM_STATUS_VTABLE+0x154,
        PSU_EQUIP_STATUS_VTABLE+4,PSU_EQUIP_STATUS_VTABLE+8,PSU_EQUIP_STATUS_VTABLE+0x10,PSU_EQUIP_STATUS_VTABLE+0x154};
    for(u32 i=0;i<COUNT(status_guards);i++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;u8 *byte=(u8*)status_guards[i];*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&*byte==(original[status_guards[i]-0x400000]^1));
    }
    puts("12 status text dependency mutation guards PASS");
    /* Optional large-map projection call: default plan remains unchanged.
       Scope the extra write to UI-enabled, non-default scale only. */
    for(u32 mask=0;mask<=126;mask+=2){
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(mask,1);
        ui_scale_percent=75;HOST_CHECK(install()==1);
        assert_plan_owners(base_owners(),0);
        u32 found=0;for(u32 i=0;i<plan_count;i++)if(plan[i].site==PSU_LARGE_MAP_CAMERA_CALL){HOST_CHECK(plan[i].feature==FEATURE_UI&&plan[i].length==5);found++;}
        HOST_CHECK(found==((mask&2)?1:0));
    }
    const u32 projection_guards[]={PSU_SMALL_PROJ_VA_5D4B00,PSU_SMALL_PROJ_VA_5D4B20,PSU_SMALL_PROJ_VA_5D4B40,PSU_SMALL_PROJ_VA_5D4B60,PSU_SMALL_PROJ_VA_88F8C4,PSU_LARGE_MAP_CAMERA_CALL,PSU_LARGE_MAP_ENTRY_CALL,PSU_LARGE_PROJ_VA_5D45BF,PSU_LARGE_PROJ_VA_5D50A0,PSU_LARGE_PROJ_VA_5D4B80,PSU_LARGE_PROJ_VA_5D4A80,PSU_LARGE_PROJ_VA_5D4AA0,PSU_LARGE_PROJ_VA_5D4AC0,PSU_LARGE_PROJ_VA_5D4AE0,PSU_LARGE_PROJ_VA_88F8F4,PSU_LARGE_PROJ_VA_88F924,PSU_LARGE_PROJ_VA_489793,PSU_LARGE_PROJ_VA_4897B3,PSU_LARGE_PROJ_VA_4897D3};
    for(u32 i=0;i<COUNT(projection_guards);i++){
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(6|64,1);ui_scale_percent=100;
        u8 *byte=(u8*)projection_guards[i];*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&*byte==(original[projection_guards[i]-0x400000]^1));
    }
    const struct {u32 va,length;} telop_guards[]={
        {PSU_TELOP_648482_SITE,sizeof((u8[])PSU_TELOP_648482_SIG)},
        {PSU_TELOP_64849A_SITE,sizeof((u8[])PSU_TELOP_64849A_SIG)},
        {PSU_TELOP_INV_W_SITE,4},
        {PSU_TELOP_INV_H_SITE,4},
        {PSU_TELOP_ANCHOR_X_SITE,4},
        {PSU_TELOP_ANCHOR_Y_SITE,4},
        {PSU_TELOP_TEXT_Y_SITE,4},
    };
    u32 telop_mutations=0;
    for(u32 i=0;i<COUNT(telop_guards);i++)for(u32 j=0;j<telop_guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;
        u8 *byte=(u8*)(uintptr_t)(telop_guards[i].va+j);*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);
        *byte^=1;HOST_CHECK(!memcmp(p,original,0xab0000));++telop_mutations;
    }
    printf("%u mission-title layout dependency byte mutations fail closed PASS\n",telop_mutations);
    const struct {u32 va,length;} radar_owner_guards[]={
        {PSU_RADAR_MANAGER_VTABLE,4},{PSU_RADAR_FRAME_VTABLE,4},
        {PSU_RADAR_OWNER_59D435_SITE,sizeof((u8[])PSU_RADAR_OWNER_59D435_SIG)},
        {PSU_RADAR_OWNER_59D45C_SITE,sizeof((u8[])PSU_RADAR_OWNER_59D45C_SIG)},
        {PSU_RADAR_OWNER_59D477_SITE,sizeof((u8[])PSU_RADAR_OWNER_59D477_SIG)},
        {PSU_RADAR_OWNER_59DEE6_SITE,sizeof((u8[])PSU_RADAR_OWNER_59DEE6_SIG)},
        {PSU_RADAR_OWNER_59E061_SITE,sizeof((u8[])PSU_RADAR_OWNER_59E061_SIG)},
        {PSU_RADAR_OWNER_59D5C7_SITE,sizeof((u8[])PSU_RADAR_OWNER_59D5C7_SIG)},
        {PSU_RADAR_OWNER_59D60B_SITE,sizeof((u8[])PSU_RADAR_OWNER_59D60B_SIG)},
        {PSU_RADAR_OWNER_5D5460_SITE,sizeof((u8[])PSU_RADAR_OWNER_5D5460_SIG)},
        {PSU_RADAR_OWNER_5D52C0_SITE,sizeof((u8[])PSU_RADAR_OWNER_5D52C0_SIG)},
        {PSU_RADAR_OWNER_5D6100_SITE,sizeof((u8[])PSU_RADAR_OWNER_5D6100_SIG)},
        {PSU_RADAR_OWNER_5D2CB0_SITE,sizeof((u8[])PSU_RADAR_OWNER_5D2CB0_SIG)},
        {PSU_RADAR_OWNER_5D52F0_SITE,sizeof((u8[])PSU_RADAR_OWNER_5D52F0_SIG)},
    };
    u32 radar_owner_mutations=0;
    for(u32 i=0;i<COUNT(radar_owner_guards);i++)for(u32 j=0;j<radar_owner_guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;ui_scale_percent=100;
        u8 *byte=(u8*)(uintptr_t)(radar_owner_guards[i].va+j);*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);
        *byte^=1;HOST_CHECK(!memcmp(p,original,0xab0000));++radar_owner_mutations;
    }
    printf("%u radar frame-owner dependency byte mutations fail closed PASS\n",radar_owner_mutations);
    const struct {u32 va,length;} radar_cache_guards[]={
        {PSU_RADAR_CAMERA_WRAPPER_VTABLE,4},{PSU_RADAR_CAMERA_CORE_VTABLE,4},
        {PSU_RADAR_CACHE_489AE0_SITE,sizeof((u8[])PSU_RADAR_CACHE_489AE0_SIG)},
        {PSU_RADAR_CACHE_489B00_SITE,sizeof((u8[])PSU_RADAR_CACHE_489B00_SIG)},
        {PSU_RADAR_CACHE_489B20_SITE,sizeof((u8[])PSU_RADAR_CACHE_489B20_SIG)},
        {PSU_RADAR_CACHE_489B40_SITE,sizeof((u8[])PSU_RADAR_CACHE_489B40_SIG)},
        {PSU_RADAR_CACHE_4896D0_SITE,sizeof((u8[])PSU_RADAR_CACHE_4896D0_SIG)},
        {PSU_RADAR_CACHE_4896F0_SITE,sizeof((u8[])PSU_RADAR_CACHE_4896F0_SIG)},
        {PSU_RADAR_CACHE_489710_SITE,sizeof((u8[])PSU_RADAR_CACHE_489710_SIG)},
        {PSU_RADAR_CACHE_489720_SITE,sizeof((u8[])PSU_RADAR_CACHE_489720_SIG)},
        {PSU_RADAR_CACHE_489740_SITE,sizeof((u8[])PSU_RADAR_CACHE_489740_SIG)},
        {PSU_RADAR_CACHE_489760_SITE,sizeof((u8[])PSU_RADAR_CACHE_489760_SIG)},
        {PSU_RADAR_CACHE_489780_SITE,sizeof((u8[])PSU_RADAR_CACHE_489780_SIG)},
        {PSU_RADAR_CACHE_5D49BC_SITE,sizeof((u8[])PSU_RADAR_CACHE_5D49BC_SIG)},
        {PSU_RADAR_CACHE_5D49DC_SITE,sizeof((u8[])PSU_RADAR_CACHE_5D49DC_SIG)},
        {PSU_RADAR_CACHE_488547_SITE,sizeof((u8[])PSU_RADAR_CACHE_488547_SIG)},
        {PSU_RADAR_CACHE_5D55BC_SITE,sizeof((u8[])PSU_RADAR_CACHE_5D55BC_SIG)},
        {PSU_RADAR_CACHE_5D55DC_SITE,sizeof((u8[])PSU_RADAR_CACHE_5D55DC_SIG)},
        {PSU_RADAR_CACHE_489040_SITE,sizeof((u8[])PSU_RADAR_CACHE_489040_SIG)},
        {PSU_RADAR_CACHE_489060_SITE,sizeof((u8[])PSU_RADAR_CACHE_489060_SIG)},
        {PSU_RADAR_CACHE_5D54AF_SITE,sizeof((u8[])PSU_RADAR_CACHE_5D54AF_SIG)},
        {PSU_RADAR_CACHE_489A60_SITE,sizeof((u8[])PSU_RADAR_CACHE_489A60_SIG)},
    };
    u32 cache_mutations=0;
    for(u32 live=0;live<2;live++)for(u32 i=0;i<COUNT(radar_cache_guards);i++)for(u32 j=0;j<radar_cache_guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();enabled_features=live?config_effective_features(70,1):6;ui_scale_percent=live?100:75;
        u8 *byte=(u8*)(uintptr_t)(radar_cache_guards[i].va+j);*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);
        *byte^=1;HOST_CHECK(!memcmp(p,original,0xab0000));++cache_mutations;
    }
    printf("%u radar camera-cache dependency byte mutations fail closed PASS\n",cache_mutations);
    memcpy(p,original,0xab0000);reset();enabled_features=6;ui_scale_percent=75;
    HOST_CHECK(install()==1&&flushes>0);u32 final_flush=flushes;
    memcpy(p,original,0xab0000);reset();enabled_features=6;ui_scale_percent=75;fail_flush=final_flush;
    HOST_CHECK(install()==-2&&!memcmp(p,original,0xab0000));
    ui_scale_percent=100;
    puts("64 optional projection combinations, nineteen guard mutations and rollback PASS");
    {static const struct {u32 va,n;u8 bytes[32];} guards[]=PSU_LIST_INLINE_GUARDS;
     u32 mutations=0;
     for(u32 i=0;i<COUNT(guards);i++)for(u32 j=0;j<guards[i].n;j++){
         memcpy(p,original,0xab0000);reset();enabled_features=6;
         u8 *byte=(u8*)(uintptr_t)(guards[i].va+j);*byte^=1;
         HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));++mutations;
         reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_list_icon_inline()&&stage_list_icon_inline());
         *byte^=1;HOST_CHECK(commit_plan()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));
     }
     for(u32 i=1;i<=3;i++)for(u32 mode=0;mode<3;mode++){
         memcpy(p,original,0xab0000);reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_list_icon_inline()&&stage_list_icon_inline());
         if(mode==0)fail_protect=2*i-1;else if(mode==1)fail_flush=i;else fail_protect=2*i;
         HOST_CHECK(commit_plan()==-2&&!journal_count&&!memcmp(p,original,0xab0000));
         for(u32 j=0;j<COUNT(protection);j++)HOST_CHECK(protection[j]==(j&1?0x20:0x02));
     }
     memcpy(p,original,0xab0000);reset();enabled_features=6;HOST_CHECK(install()==1);
     static const u32 sites[]=PSU_LIST_INLINE_SITES;
     for(u32 i=0;i<COUNT(sites);i++){
         u32 found=0;for(u32 j=0;j<plan_count;j++)if(plan[j].site==sites[i]){
             u32 rel;HOST_CHECK(plan[j].feature==FEATURE_UI&&plan[j].length==6&&plan[j].replacement[0]==0xe8&&plan[j].replacement[5]==0x90);
             memcpy(&rel,plan[j].replacement+1,4);HOST_CHECK(rel+sites[i]+5==hook_list_icon_inline);++found;
             HOST_CHECK(((u8*)(uintptr_t)sites[i])[6]==0xff&&((u8*)(uintptr_t)sites[i])[7]==0x40&&((u8*)(uintptr_t)sites[i])[8]==0x24);
         }HOST_CHECK(found==1);
     }
     printf("%u inline row ABI guard mutations (preflight and late), nine rollback faults, three checked writes and unchanged native increments PASS\n",mutations);}
    {static const struct {u32 va,n;u8 bytes[32];} guards[]=PSU_LIST_DIRECT_GUARDS;
     const u32 sites[]={PSU_VA_576FF3,PSU_VA_577170,PSU_VA_577249};u32 mutations=0;
     for(u32 i=0;i<COUNT(guards);i++)for(u32 j=0;j<guards[i].n;j++){
         memcpy(p,original,0xab0000);reset();enabled_features=6;
         u8 *byte=(u8*)(uintptr_t)(guards[i].va+j);*byte^=1;
         HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));++mutations;
         reset();plan_feature=FEATURE_UI;HOST_CHECK(verify_list_direct());
         for(u32 k=0;k<COUNT(sites);k++)HOST_CHECK(patch_call(sites[k],hook_row_direct));
         *byte^=1;HOST_CHECK(commit_plan()==-1&&protects==0&&failed_feature==FEATURE_UI);*byte^=1;
         HOST_CHECK(!memcmp(p,original,0xab0000));
     }
     reset();enabled_features=6;HOST_CHECK(install()==1);
     for(u32 i=0;i<COUNT(sites);i++){
         u32 found=0;for(u32 j=0;j<plan_count;j++)if(plan[j].site==sites[i]){
             u32 rel;HOST_CHECK(plan[j].feature==FEATURE_UI&&plan[j].length==5&&plan[j].replacement[0]==0xe8);
             memcpy(&rel,plan[j].replacement+1,4);HOST_CHECK(rel+sites[i]+5==hook_row_direct);++found;
         }HOST_CHECK(found==1);
     }
     printf("%u direct row guard mutations (preflight and late), three retained write sites PASS\n",mutations);}
    const u32 map_icon_guards[]={PSU_MAP_ICON_SLOT,PSU_MAP_ICON_TEXT_CALL,0x5d3b30,0x5d3b55,0x5d3b75,0x5d3b87,0x5d3ba7,0x5d3baa,0x5d3bca,0x5d3bd0,0x5d3bf0,0x5d3bf6,0x5d3c16,0x5d3c1c,0x5d3c3c,0x5d3c42,0x5d3c62,0x5d3c68,0x5d3c81,0x5d3180,0x5d31fc,0x5d3286,0x5d3317,0x5d33a8,0x5d3435,0x5d34c4};
    for(u32 i=0;i<COUNT(map_icon_guards);i++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;u8 *byte=(u8*)map_icon_guards[i];*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&*byte==(original[map_icon_guards[i]-0x400000]^1));
    }
    puts("26 large-map icon dependency mutation guards PASS");
    const u32 number_guards[]={PSU_NUMBER_HALF_SITE,PSU_NUMBER_HALF_CONTEXT,PSU_NUMBER_EXTENT_CONTEXT,PSU_NUMBER_SUB_CONTEXT,PSU_NUMBER_VEC_SCALE};
    for(u32 i=0;i<COUNT(number_guards);i++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;u8 *byte=(u8*)number_guards[i];*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&*byte==(original[number_guards[i]-0x400000]^1));
    }
    puts("5 combat-number centring dependency mutation guards PASS");
    const struct {u32 va,length;} rise_guards[]={
        {PSU_NUMBER_RISE_A_CALL_CTX,sizeof((u8[])PSU_NUMBER_RISE_A_CALL_CTX_SIG)},
        {PSU_NUMBER_RISE_B_CALL_CTX,sizeof((u8[])PSU_NUMBER_RISE_B_CALL_CTX_SIG)},
        {PSU_NUMBER_RISE_C_CALL_CTX,sizeof((u8[])PSU_NUMBER_RISE_C_CALL_CTX_SIG)},
        {PSU_NUMBER_RISE_C_CALL_TAIL,sizeof((u8[])PSU_NUMBER_RISE_C_CALL_TAIL_SIG)},
        {PSU_NUMBER_RISE_A_MUL_CTX,sizeof((u8[])PSU_NUMBER_RISE_A_MUL_CTX_SIG)},
        {PSU_NUMBER_RISE_B_MUL_CTX,sizeof((u8[])PSU_NUMBER_RISE_B_MUL_CTX_SIG)},
        {PSU_NUMBER_RISE_C_MUL_CTX,sizeof((u8[])PSU_NUMBER_RISE_C_MUL_CTX_SIG)},
        {PSU_NUMBER_RISE_A_RETURN,sizeof((u8[])PSU_NUMBER_RISE_A_RETURN_SIG)},
        {PSU_NUMBER_RISE_B_RETURN,sizeof((u8[])PSU_NUMBER_RISE_B_RETURN_SIG)},
        {PSU_NUMBER_RISE_C_RETURN,sizeof((u8[])PSU_NUMBER_RISE_C_RETURN_SIG)},
        {PSU_NUMBER_RISE_CONSTANT,sizeof((u8[])PSU_NUMBER_RISE_CONSTANT_SIG)},
    };
    u32 rise_mutations=0;
    for(u32 i=0;i<COUNT(rise_guards);i++)for(u32 j=0;j<rise_guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();enabled_features=6;
        u8 *byte=(u8*)(uintptr_t)(rise_guards[i].va+j);*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_UI);
        *byte^=1;HOST_CHECK(!memcmp(p,original,0xab0000));rise_mutations++;
    }
    printf("%u combat rise dependency byte mutations fail closed PASS\n",rise_mutations);
    #ifdef HAVE_LEGACY
    memcpy(p,original,0xab0000);reset();HOST_CHECK(legacy_install()==1);memcpy(full+PSU_ITEM_STATUS_VTABLE+0x154-0x400000,original+PSU_ITEM_STATUS_VTABLE+0x154-0x400000,4);memcpy(full+PSU_EQUIP_STATUS_VTABLE+0x154-0x400000,original+PSU_EQUIP_STATUS_VTABLE+0x154-0x400000,4);memcpy(full+PSU_MAP_ICON_SLOT-0x400000,original+PSU_MAP_ICON_SLOT-0x400000,4);memcpy(full+PSU_NUMBER_HALF_SITE-0x400000,original+PSU_NUMBER_HALF_SITE-0x400000,5);memcpy(full+PSU_NUMBER_RISE_A_SITE-0x400000,original+PSU_NUMBER_RISE_A_SITE-0x400000,5);memcpy(full+PSU_NUMBER_RISE_B_SITE-0x400000,original+PSU_NUMBER_RISE_B_SITE-0x400000,5);memcpy(full+PSU_NUMBER_RISE_C_SITE-0x400000,original+PSU_NUMBER_RISE_C_SITE-0x400000,5);memcpy(full+PSU_ITEM_STATUS_VTABLE+0x158-0x400000,original+PSU_ITEM_STATUS_VTABLE+0x158-0x400000,4);memcpy(full+PSU_EQUIP_STATUS_VTABLE+0x158-0x400000,original+PSU_EQUIP_STATUS_VTABLE+0x158-0x400000,4);memcpy(full+PSU_CSD_PROJECT_DESTROY_CALL-0x400000,original+PSU_CSD_PROJECT_DESTROY_CALL-0x400000,5);HOST_CHECK(!memcmp(p,full,0xab0000));printf("v0.36 parity excluding ten new UI sites, %u writes PASS\n",legacy_count);
    #endif
    for(u32 extra_mask=0;extra_mask<=126;extra_mask+=2)for(int supported=0;supported<=1;supported++){
        u32 mask=(1u<<FEATURE_HIGHFPS)|extra_mask;
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(mask,supported);
        HOST_CHECK(install()==1);assert_plan_owners(base_owners(),0);
    }
    puts("128 HighFPS mapped plans PASS");
    for(u32 extra_mask=0;extra_mask<=254;extra_mask+=2)for(int model=0;model<=1;model++)for(int native=0;native<=1;native++)for(int smooth=0;smooth<=1;smooth++){
        u32 mask=(1u<<FEATURE_HIGHFPS)|extra_mask;
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(mask,1);
        display_width=(mask&(1u<<FEATURE_RESOLUTION))?3840:0;display_height=display_width?2160:0;
        b_config_model=model;b_config_native=native||smooth;b_config_native_smooth=smooth;
        if(install()!=1){fprintf(stderr,"highfps mask %u model %d feature %u conflict %u site %08x\n",mask,model,failed_feature,conflict_feature,failed_address);return 1;}
        assert_plan_owners(base_owners(),0);
        u32 pace=0;for(u32 i=0;i<plan_count;i++)pace+=plan[i].site==PSU_TURBO_SITE;
        HOST_CHECK(pace==1);
    }
    b_config_model=b_config_native=b_config_native_smooth=0;display_width=display_height=0;
    puts("1024 combined HighFPS/model/native audit/smoothing/resolution feature plans PASS");
    /* Sample none/all, singleton and pair policies by default; --exhaustive
       enables the extended graphics-policy matrix. */
    #ifdef SAMPLE_MIXED
    for(u32 g=0;g<2048;g++)if(g==0||g==2047||__builtin_popcount(g)<=2)for(u32 other=0;other<32;other+=7){
#else
    for(u32 g=0;g<2048;g++)for(u32 other=0;other<32;other++){
#endif
        u32 ids[]={12,14,16,17,18,19,20,21,22,23,25},mask=6|128|64;
        if(other&1)mask|=1u<<FEATURE_HIGHFPS;
        if(other&2)mask|=1u<<FEATURE_PRESENT_PRECISION;
        if(other&4)mask|=1u<<FEATURE_MODERN_CONTROLLER;
        for(u32 k=0;k<11;k++)if(g&(1u<<k))mask|=1u<<ids[k];
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(mask,(other&8)!=0);
        display_width=2560;display_height=1440;ui_scale_percent=(other&16)?75:100;
        b_config_model=b_config_native=b_config_native_smooth=(other&1)!=0;
        int rc=install();if(rc!=1){fprintf(stderr,"graphics=%u other=%u rc=%d feature=%u site=%08x conflict=%u\n",g,other,rc,failed_feature,failed_address,conflict_feature);return 1;}
        u32 graphics_count=0,bcount=0;for(u32 i=0;i<plan_count;i++){graphics_count+=plan[i].feature==FEATURE_GRAPHICS;bcount+=plan[i].feature==FEATURE_HIGHFPS;}
        HOST_CHECK((bcount!=0)==((other&1)!=0));if(g==2047)HOST_CHECK(graphics_count);if(!g&&!(other&8))HOST_CHECK(!graphics_count);if(!g&&(other&8))HOST_CHECK(graphics_count);
        u32 material_count=0;for(u32 i=0;i<plan_count;i++){PlannedPatch*q=&plan[i];u32 rel;if(q->feature!=FEATURE_GRAPHICS||q->length<5||q->replacement[0]!=0xe8)continue;memcpy(&rel,q->replacement+1,4);if(!strncmp(hook_name(q->site+5+rel),"hook_mt_",8))material_count++;}
        HOST_CHECK((material_count!=0)==(feature_enabled(FEATURE_GRAPHICS_CAPTURE)||feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)));
        assert_plan_owners(base_owners(),g?(1u<<FEATURE_GRAPHICS):0);
    }
    /* Direct controller policy adds five native lifecycle and vibration calls to the existing observer. */
    const u32 modern_guards[]={0x77802f,0x7733e2,0x773414,0x773494,0x7734c2,0x773520,0x773551,0x85a4c0,0x85a4e0,0x778283,0x778969,0x778a97,0x777bf0,0x777cb0,0x777c80,0x7735b7,0x7735c7,0x7735e7,0x7735f0,0x778960,0x778a90,0x778376,0x86c78c,0x7789b0,0x7789a1,0x778a24,0x778a54,0x778ad2,0x773279,0x7733b9,0x77330c,0x7735c2,0x7735eb};
    for(u32 i=0;i<COUNT(modern_guards);i++){
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(1u<<FEATURE_MODERN_CONTROLLER,0);
        u8 *byte=(u8*)modern_guards[i];*byte^=1;HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_INPUT);*byte^=1;HOST_CHECK(!memcmp(p,original,0xab0000));
        HOST_CHECK(install()==1);assert_plan_owners(1u<<FEATURE_INPUT,0);
        memcpy(p,original,0xab0000);reset();enabled_features=1u<<FEATURE_INPUT;
        *byte^=1;HOST_CHECK(install()==1);assert_plan_owners(1u<<FEATURE_INPUT,0); /* stock observer does not depend on modern-only spans */
    }
    puts("33 direct controller guard mutations and input ownership PASS");
    /* Ordinary visual-phase timing dependencies are read-only, but required. */
    const struct {u32 va,length;} ordinary_guards[]={
        {PSU_B_ORD_DRAW_PAIR,sizeof((u8[])PSU_B_ORD_DRAW_PAIR_SIG)},
        {PSU_B_ORD_TICK_ADVANCE,sizeof((u8[])PSU_B_ORD_TICK_ADVANCE_SIG)},
        {PSU_B_ORD_FRAME_MAINT,sizeof((u8[])PSU_B_ORD_FRAME_MAINT_SIG)},
        {PSU_B_CAM_VIEW_SET,sizeof((u8[])PSU_B_CAM_VIEW_SET_SIG)},
        {PSU_B_CAM_PROJ_SET,sizeof((u8[])PSU_B_CAM_PROJ_SET_SIG)},
        {PSU_B_CAM_LIGHT_REFRESH,sizeof((u8[])PSU_B_CAM_LIGHT_REFRESH_SIG)},
        {PSU_B_CAM_LIGHT_TAIL,sizeof((u8[])PSU_B_CAM_LIGHT_TAIL_SIG)},
        {PSU_B_CAM_LIGHT_LOOP,sizeof((u8[])PSU_B_CAM_LIGHT_LOOP_SIG)},
        {PSU_B_CAM_DIRTY,sizeof((u8[])PSU_B_CAM_DIRTY_SIG)},
        {PSU_B_CAM_GROUP4,sizeof((u8[])PSU_B_CAM_GROUP4_SIG)},
        {PSU_B_CAM_DRAW_RETURN,sizeof((u8[])PSU_B_CAM_DRAW_RETURN_SIG)},
        {PSU_B_CAM_COPY,sizeof((u8[])PSU_B_CAM_COPY_SIG)},
        {PSU_B_CAM_DEVICE,sizeof((u8[])PSU_B_CAM_DEVICE_SIG)},
        {PSU_B_CSD_EVAL_ARGS,sizeof((u8[])PSU_B_CSD_EVAL_ARGS_SIG)},
        {PSU_B_CSD_EVAL,sizeof((u8[])PSU_B_CSD_EVAL_SIG)},
        {PSU_B_CSD_CLOCK,sizeof((u8[])PSU_B_CSD_CLOCK_SIG)},
        {PSU_B_CSD_CLOCK_JOIN,sizeof((u8[])PSU_B_CSD_CLOCK_JOIN_SIG)},
        {PSU_B_CSD_DRAW_ARGS,sizeof((u8[])PSU_B_CSD_DRAW_ARGS_SIG)},
        {PSU_B_CSD_DRAW,sizeof((u8[])PSU_B_CSD_DRAW_SIG)},
        {PSU_B_CSD_CHANNEL_ARGS,sizeof((u8[])PSU_B_CSD_CHANNEL_ARGS_SIG)},
        {PSU_B_CSD_CHANNEL,sizeof((u8[])PSU_B_CSD_CHANNEL_SIG)},
        {PSU_B_CSD_SCENE_VTABLE,sizeof((u8[])PSU_B_CSD_SCENE_VTABLE_SIG)},
        {PSU_B_CSD_DELTA,sizeof((u8[])PSU_B_CSD_DELTA_SIG)},
        {PSU_B_CSD_EVAL_RET,sizeof((u8[])PSU_B_CSD_EVAL_RET_SIG)},
        {PSU_B_CSD_CHANNEL_RET,sizeof((u8[])PSU_B_CSD_CHANNEL_RET_SIG)},
        {PSU_B_CSD_CAST_ARGS,sizeof((u8[])PSU_B_CSD_CAST_ARGS_SIG)},
        {PSU_B_CSD_CAST,sizeof((u8[])PSU_B_CSD_CAST_SIG)},
        {PSU_B_CSD_CAST_DERIVE,sizeof((u8[])PSU_B_CSD_CAST_DERIVE_SIG)},
        {PSU_B_CSD_CAST_FLAGS,sizeof((u8[])PSU_B_CSD_CAST_FLAGS_SIG)},
        {PSU_B_CSD_CAST_OVERRIDE,sizeof((u8[])PSU_B_CSD_CAST_OVERRIDE_SIG)},
        {PSU_B_CSD_CAST_MASK,sizeof((u8[])PSU_B_CSD_CAST_MASK_SIG)},
        {PSU_B_CSD_PARENT,sizeof((u8[])PSU_B_CSD_PARENT_SIG)},
        {PSU_B_CSD_CURRENT,sizeof((u8[])PSU_B_CSD_CURRENT_SIG)},
        {PSU_B_CSD_SELF_PARENT,sizeof((u8[])PSU_B_CSD_SELF_PARENT_SIG)},
        {PSU_B_CSD_GROUP,sizeof((u8[])PSU_B_CSD_GROUP_SIG)},
        {PSU_B_CSD_GROUP_CAST,sizeof((u8[])PSU_B_CSD_GROUP_CAST_SIG)},
        {PSU_B_CSD_GROUP_LIST,sizeof((u8[])PSU_B_CSD_GROUP_LIST_SIG)},
        {PSU_B_CSD_CAST_MOTION,sizeof((u8[])PSU_B_CSD_CAST_MOTION_SIG)},
        {PSU_B_CSD_CAST_NO_MOTION,sizeof((u8[])PSU_B_CSD_CAST_NO_MOTION_SIG)},
        {PSU_B_CSD_CANVAS_DIM,sizeof((u8[])PSU_B_CSD_CANVAS_DIM_SIG)},
        {PSU_B_CSD_CANVAS_ASPECT,sizeof((u8[])PSU_B_CSD_CANVAS_ASPECT_SIG)},
        {PSU_B_CSD_CANVAS_ORIGIN,sizeof((u8[])PSU_B_CSD_CANVAS_ORIGIN_SIG)},
        {PSU_B_CSD_SUBMIT_TEXTURED,sizeof((u8[])PSU_B_CSD_SUBMIT_TEXTURED_SIG)},
        {PSU_B_CSD_SUBMIT_PLAIN,sizeof((u8[])PSU_B_CSD_SUBMIT_PLAIN_SIG)},
        {PSU_B_CSD_SUBMIT_MULTI,sizeof((u8[])PSU_B_CSD_SUBMIT_MULTI_SIG)},
        {PSU_B_CSD_SUBMIT_COMPACT,sizeof((u8[])PSU_B_CSD_SUBMIT_COMPACT_SIG)},
        {PSU_B_CSD_RENDERER_INIT,sizeof((u8[])PSU_B_CSD_RENDERER_INIT_SIG)},
        {PSU_B_CSD_RENDERER_SLOT_A,sizeof((u8[])PSU_B_CSD_RENDERER_SLOT_A_SIG)},
        {PSU_B_CSD_RENDERER_SLOT_B,sizeof((u8[])PSU_B_CSD_RENDERER_SLOT_B_SIG)},
        {PSU_B_CSD_RENDERER_GET,sizeof((u8[])PSU_B_CSD_RENDERER_GET_SIG)},
        {PSU_B_CSD_RENDERER_SUBMIT,sizeof((u8[])PSU_B_CSD_RENDERER_SUBMIT_SIG)},
        {PSU_B_CSD_RENDERER_SUBMIT_TAIL,sizeof((u8[])PSU_B_CSD_RENDERER_SUBMIT_TAIL_SIG)},
        {PSU_B_CSD_ANCHOR_WRAPPER,sizeof((u8[])PSU_B_CSD_ANCHOR_WRAPPER_SIG)},
        {PSU_B_CSD_ANCHOR_RETURN,sizeof((u8[])PSU_B_CSD_ANCHOR_RETURN_SIG)},
        {PSU_B_CSD_ANCHOR_INNER,sizeof((u8[])PSU_B_CSD_ANCHOR_INNER_SIG)},
        {PSU_B_CSD_ANCHOR_RATIO,sizeof((u8[])PSU_B_CSD_ANCHOR_RATIO_SIG)},
        {PSU_B_CSD_ANCHOR_OUTPUT,sizeof((u8[])PSU_B_CSD_ANCHOR_OUTPUT_SIG)},
        {PSU_B_CSD_ANCHOR_TINT_PTR,sizeof((u8[])PSU_B_CSD_ANCHOR_TINT_PTR_SIG)},
        {PSU_B_CSD_ANCHOR_AFFINE,sizeof((u8[])PSU_B_CSD_ANCHOR_AFFINE_SIG)},
        {PSU_B_CSD_ANCHOR_ORIGIN,sizeof((u8[])PSU_B_CSD_ANCHOR_ORIGIN_SIG)},
        {PSU_B_CSD_ANCHOR_CACHED_STATUS,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHED_STATUS_SIG)},
        {PSU_B_CSD_ANCHOR_CACHED_RANK,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHED_RANK_SIG)},
        {PSU_B_CSD_ANCHOR_TEXT,sizeof((u8[])PSU_B_CSD_ANCHOR_TEXT_SIG)},
        {PSU_B_CSD_ANCHOR_ICON,sizeof((u8[])PSU_B_CSD_ANCHOR_ICON_SIG)},
        {PSU_B_CSD_ANCHOR_MIXED,sizeof((u8[])PSU_B_CSD_ANCHOR_MIXED_SIG)},
        {PSU_B_CSD_ANCHOR_CACHE_596,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHE_596_SIG)},
        {PSU_B_CSD_ANCHOR_CACHE_5AE,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHE_5AE_SIG)},
        {PSU_B_CSD_ANCHOR_CACHE_5AEB,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHE_5AEB_SIG)},
        {PSU_B_CSD_ANCHOR_CACHE_5B6,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHE_5B6_SIG)},
        {PSU_B_CSD_ANCHOR_CACHE_5BB1,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHE_5BB1_SIG)},
        {PSU_B_CSD_ANCHOR_CACHE_5BBC,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHE_5BBC_SIG)},
        {PSU_B_CSD_ANCHOR_CACHE_5BE,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHE_5BE_SIG)},
        {PSU_B_CSD_ANCHOR_CACHE_69C,sizeof((u8[])PSU_B_CSD_ANCHOR_CACHE_69C_SIG)},
        {PSU_B_CSD_RENDERER_FORMAT,sizeof((u8[])PSU_B_CSD_RENDERER_FORMAT_SIG)},
        {PSU_B_CSD_COPY_COMPACT,sizeof((u8[])PSU_B_CSD_COPY_COMPACT_SIG)},
        {PSU_B_CSD_COPY_EXTENDED,sizeof((u8[])PSU_B_CSD_COPY_EXTENDED_SIG)},
        {PSU_B_CSD_LOCKED_COMPACT,sizeof((u8[])PSU_B_CSD_LOCKED_COMPACT_SIG)},
        {PSU_B_CSD_LOCKED_EXTENDED,sizeof((u8[])PSU_B_CSD_LOCKED_EXTENDED_SIG)},
        {PSU_B_CSD_SUBMIT_UP,sizeof((u8[])PSU_B_CSD_SUBMIT_UP_SIG)},
        {PSU_B_CSD_SUBMIT_VB,sizeof((u8[])PSU_B_CSD_SUBMIT_VB_SIG)},
        {PSU_B_CSD_COMPACT_SOURCE,sizeof((u8[])PSU_B_CSD_COMPACT_SOURCE_SIG)},
        {PSU_B_CSD_TEXTURED_SOURCE,sizeof((u8[])PSU_B_CSD_TEXTURED_SOURCE_SIG)},
        {PSU_B_CSD_PLAIN_SOURCE,sizeof((u8[])PSU_B_CSD_PLAIN_SOURCE_SIG)},
        {PSU_B_CSD_MULTI_SOURCE,sizeof((u8[])PSU_B_CSD_MULTI_SOURCE_SIG)},
    };
    u32 ordinary_mutations=0;
    for(u32 i=0;i<COUNT(ordinary_guards);i++)for(u32 j=0;j<ordinary_guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(1u<<FEATURE_HIGHFPS,0);
        u8 *byte=(u8*)(uintptr_t)(ordinary_guards[i].va+j);*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_HIGHFPS);
        *byte^=1;HOST_CHECK(!memcmp(p,original,0xab0000));++ordinary_mutations;
    }
    printf("%u ordinary phase dependency byte mutations fail closed PASS\n",ordinary_mutations);
    /* Every byte of each new read-only curve dependency must fail closed. */
    const struct {u32 va,length;} bezier_guards[]={
        {PSU_B_MATERIAL_BEZIER_SCALAR,sizeof((u8[])PSU_B_MATERIAL_BEZIER_SCALAR_SIG)},
        {PSU_B_MATERIAL_BEZIER_VALUE,sizeof((u8[])PSU_B_MATERIAL_BEZIER_VALUE_SIG)},
        {PSU_B_MATERIAL_BEZIER_SOLVER,sizeof((u8[])PSU_B_MATERIAL_BEZIER_SOLVER_SIG)},
        {PSU_B_MATERIAL_BEZIER_NEWTON,sizeof((u8[])PSU_B_MATERIAL_BEZIER_NEWTON_SIG)},
        {PSU_B_MATERIAL_BEZIER_STOP,sizeof((u8[])PSU_B_MATERIAL_BEZIER_STOP_SIG)},
        {PSU_B_MATERIAL_BEZIER_DISPATCH,sizeof((u8[])PSU_B_MATERIAL_BEZIER_DISPATCH_SIG)},
        {PSU_B_MATERIAL_BEZIER_CONST,sizeof((u8[])PSU_B_MATERIAL_BEZIER_CONST_SIG)},
        {PSU_B_MATERIAL_BEZIER_EPS,sizeof((u8[])PSU_B_MATERIAL_BEZIER_EPS_SIG)},
        {PSU_B_MATERIAL_BEZIER_DELTA,sizeof((u8[])PSU_B_MATERIAL_BEZIER_DELTA_SIG)},
    };
    u32 bezier_mutations=0;
    for(u32 i=0;i<COUNT(bezier_guards);i++)for(u32 j=0;j<bezier_guards[i].length;j++){
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(1u<<FEATURE_HIGHFPS,0);
        u8 *byte=(u8*)(uintptr_t)(bezier_guards[i].va+j);*byte^=1;
        HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_HIGHFPS);
        *byte^=1;HOST_CHECK(!memcmp(p,original,0xab0000));
        ++bezier_mutations;
    }
    printf("%u Bezier dependency byte mutations fail closed PASS\n",bezier_mutations);
    /* Non-16:9 overrides use the same checked native table writer. */
    const u32 fit_modes[][2]={{1600,1200},{1920,1200},{2560,1080},{3440,1440},{5120,1440},{7680,2160},{1280,768},{1280,800},{2560,720},{7680,720}};
    for(u32 m=0;m<COUNT(fit_modes);m++){
        memcpy(p,original,0xab0000);reset();enabled_features=6|(1u<<FEATURE_RESOLUTION);
        display_width=fit_modes[m][0];display_height=fit_modes[m][1];ui_scale_percent=75;
        HOST_CHECK(install()==1&&*(u32*)(PSU_RESOLUTION_TABLE+40)==display_width&&*(u32*)(PSU_RESOLUTION_TABLE+44)==display_height);
        HOST_CHECK(!memcmp((void*)PSU_RESOLUTION_TABLE,original+PSU_RESOLUTION_TABLE-0x400000,40));
    }
    /* Scene FOV alone has three optional same-owner writes. */
    memcpy(p,original,0xab0000);reset();enabled_features=6;ui_scale_percent=100;
    display_width=display_height=0;scene_fov_percent=125;
    HOST_CHECK(install()==1&&scene_camera_installed);assert_plan_owners(base_owners(),0);
    for(u32 i=0;i<3;i++){u32 sites[]={PSU_SCENE_PROJECTION_CALL,PSU_SCENE_COPY_DIRTY_SITE,PSU_SCENE_PUBLISH_SITE};u32 found=0;for(u32 j=0;j<plan_count;j++)if(plan[j].site==sites[i]){HOST_CHECK(plan[j].feature==FEATURE_UI);found++;}HOST_CHECK(found==1);}
    memcpy(p,original,0xab0000);reset();enabled_features=6;
    *(u8*)PSU_SCENE_COPY_DIRTY_SITE^=1;HOST_CHECK(install()==-1&&protects==0);*(u8*)PSU_SCENE_COPY_DIRTY_SITE^=1;HOST_CHECK(!memcmp(p,original,0xab0000));
    memcpy(p,original,0xab0000);reset();enabled_features=4;HOST_CHECK(install()==1&&plan_count==4&&scene_camera_installed);
    memcpy(p,original,0xab0000);reset();enabled_features=0;HOST_CHECK(install()==1&&plan_count==3&&scene_camera_installed);
    scene_fov_percent=100;
    memcpy(p,original,0xab0000);reset();enabled_features=0;HOST_CHECK(install()==1&&plan_count==0&&!scene_camera_installed&&!memcmp(p,original,0xab0000));
    memcpy(p,original,0xab0000);reset();enabled_features=(1u<<FEATURE_RESOLUTION);display_width=3440;display_height=1440;HOST_CHECK(install()==1&&plan_count==4&&scene_camera_installed);
    memcpy(p,original,0xab0000);reset();enabled_features=6|(1u<<FEATURE_RESOLUTION);display_width=3440;display_height=1440;HOST_CHECK(install()==1&&scene_camera_installed);assert_plan_owners(base_owners(),0);
    /* A rounded widescreen pair reaches the same guarded native slot-5 writer. */
    for(u32 k=50;k<=100;k+=25){
        memcpy(p,original,0xab0000);reset();enabled_features=6|(1u<<FEATURE_RESOLUTION);display_width=1366;display_height=768;ui_scale_percent=k;
        HOST_CHECK(install()==1&&*(u32*)(PSU_RESOLUTION_TABLE+40)==1366&&*(u32*)(PSU_RESOLUTION_TABLE+44)==768);
        HOST_CHECK(!memcmp((void*)PSU_RESOLUTION_TABLE,original+PSU_RESOLUTION_TABLE-0x400000,40));
    }
    /* Reserved native slots and below-reference custom modes still fail closed. */
    const u32 refused_modes[][2]={{1279,768},{1920,719},{1280,960},{1280,1024},{1280,1281}};
    for(u32 i=0;i<COUNT(refused_modes);i++){
        memcpy(p,original,0xab0000);reset();enabled_features=6|(1u<<FEATURE_RESOLUTION);
        display_width=refused_modes[i][0];display_height=refused_modes[i][1];
        HOST_CHECK(install()==-1&&protects==0&&!memcmp(p,original,0xab0000));
    }
    puts("rounded and uniform-fit slot-5 writes, reference-axis admission and reserved/invalid refusal PASS");
    /* Combine the optional camera owner with representative graphics, timing,
       controller and frontend requests, and both routes to camera admission. */
    for(u32 i=0;i<32;i++){
        u32 mask=6u|(1u<<FEATURE_RESOLUTION);
        if(i&1)mask|=1u<<FEATURE_HIGHFPS;
        if(i&2)mask|=1u<<FEATURE_PRESENT_PRECISION;
        if(i&4)mask|=1u<<FEATURE_MODERN_CONTROLLER;
        if(i&8)mask|=(1u<<FEATURE_SCENE_MSAA)|(1u<<FEATURE_CUTOUT_AA)|(1u<<FEATURE_PER_PIXEL)|(1u<<FEATURE_LIVE_AO)|(1u<<FEATURE_SOFT_PARTICLES)|(1u<<FEATURE_BLOOM);
        ui_scale_percent=75;scene_fov_percent=100;display_width=2560;display_height=1440;
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(mask,(i&16)!=0);
        HOST_CHECK(install()==1&&!scene_camera_installed);u32 count=plan_count;
        for(u32 route=0;route<2;route++){
            scene_fov_percent=route?100:125;display_width=route?3440:2560;display_height=1440;
            memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(mask,(i&16)!=0);
            HOST_CHECK(install()==1&&scene_camera_installed&&plan_count==count+3);
        }
    }
    puts("64 combined FOV/aspect, graphics, HighFPS, controller and frontend camera plans PASS");
    ui_scale_percent=100;scene_fov_percent=100;display_width=2560;display_height=1440;
    /* Prepared FOV is independent of UI and starts at neutral 100. No B
       ownership conflict and no additional writes for non-neutral startup. */
    for(u32 b=0;b<2;b++){
        u32 req=(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST)|(b?(1u<<FEATURE_HIGHFPS):0);
        memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(req,1);
        HOST_CHECK(install()==1&&scene_camera_installed&&scene_camera_live_installed);
        u32 count=plan_count,scene_count=0,refresh=0;
        for(u32 i=0;i<plan_count;i++)if(plan[i].feature==FEATURE_UI){scene_count++;refresh+=plan[i].site==PSU_SCENE_REFRESH_SITE;}
        HOST_CHECK(scene_count==4&&refresh==1);memcpy(full,p,0xab0000);
        scene_fov_percent=120;memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(req,1);
        HOST_CHECK(install()==1&&scene_camera_live_installed&&plan_count==count&&!memcmp(p,full,0xab0000));
        scene_fov_percent=100;memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(req,1);
        *(u8*)PSU_SCENE_REFRESH_SITE^=1;HOST_CHECK(install()==-1&&protects==0&&!scene_camera_live_installed);*(u8*)PSU_SCENE_REFRESH_SITE^=1;
    }
    memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features((1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST),0);
    HOST_CHECK(install()==1&&!scene_camera_installed&&!scene_camera_live_installed&&!plan_count);
    puts("Prepared neutral/non-neutral FOV without UI, with/without B, signature rejection and lean opt-out PASS");
    /* Prepared graphics adds candidate-material and scene-camera claims to
       the safe effect set. Compare the remaining actual bytes. */
    {u32 requested=(1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST);
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested,1);HOST_CHECK(install()==1);u32 count=plan_count;memcpy(full,p,0xab0000);
     u32 material_count=0,scene_count=0;for(u32 i=0;i<plan_count;i++){PlannedPatch*q=&plan[i];u32 rel;if(q->feature==FEATURE_UI){scene_count++;continue;}if(q->feature!=FEATURE_GRAPHICS||q->length<5||q->replacement[0]!=0xe8)continue;memcpy(&rel,q->replacement+1,4);if(!strncmp(hook_name(q->site+5+rel),"hook_mt_",8))material_count++;}HOST_CHECK(material_count&&scene_count);
     /* A linked debug frontend prepares the same dormant hooks even when only
        the individual effect flags (not LiveGraphicsTesting) are requested. */
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features((requested&~(1u<<FEATURE_LIVE_GRAPHICS_TEST))|(1u<<FEATURE_SCENE_MSAA)|(1u<<FEATURE_CUTOUT_AA)|(1u<<FEATURE_MESH_FILTER)|(1u<<FEATURE_PER_PIXEL)|(1u<<FEATURE_BLOOM)|(1u<<FEATURE_LIVE_AO)|(1u<<FEATURE_SOFT_PARTICLES)|(1u<<FEATURE_SDF_FONT),1);HOST_CHECK(install()==1&&plan_count==count&&!memcmp(p,full,0xab0000));
     puts("Dormant graphics prepare equals explicit effect claims plus candidate material and scene camera sites; shared post ownership PASS");}
    /* Extended quality uses the existing graphics owner; compare against the
       otherwise identical combined plan, including dormant comparison hooks. */
    {u32 requested=6u|(1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST);
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested,1);HOST_CHECK(install()==1);u32 count=plan_count;
     graphics_distance_scale=200;graphics_dof_scale=150;graphics_low_detail_limit=64;graphics_high_detail_limit=88;
     for(u32 which=1;which<4;++which){
         u32 extra=((which&1)?(1u<<FEATURE_EXTENDED_DETAIL):0)|((which&2)?(1u<<FEATURE_EXTENDED_LOD):0);
         memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested|extra,1);
         HOST_CHECK(install()==1&&plan_count==count+((which&1)?13:0)+((which&2)?4:0));
     }
     graphics_model_capacity=120;
     for(u32 which=1;which<4;++which){
         u32 extra=((which&1)?(1u<<FEATURE_EXTENDED_DETAIL):0)|((which&2)?(1u<<FEATURE_EXTENDED_LOD):0);
         memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested|extra,1);
         HOST_CHECK(install()==1&&plan_count==count+((which&1)?13:0)+((which&2)?47:0));
     }
     graphics_distance_scale=100;graphics_dof_scale=100;graphics_low_detail_limit=0;graphics_high_detail_limit=0;
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(requested|(1u<<FEATURE_EXTENDED_LOD),1);
     HOST_CHECK(install()==1&&plan_count==count+43);
     graphics_model_capacity=100;
     puts("Extended native quality combined plan PASS");}
    /* Capacity-only requests add exactly one write, with or without expanded LOD. */
    {u32 requested=(1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_DEBUG)|(1u<<FEATURE_LIVE_GRAPHICS_TEST);
     graphics_object_effect_capacity=512;
     for(u32 lod=0;lod<2;++lod){
         graphics_model_capacity=lod?120:100;
         u32 req=requested|(lod?(1u<<FEATURE_EXTENDED_LOD):0);
         memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(req,1);
         HOST_CHECK(install()==1);u32 count=plan_count;
         memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(req|(1u<<FEATURE_OBJECT_EFFECT_CAPACITY),1);
         HOST_CHECK(install()==1&&plan_count==count+1);
     }
     graphics_model_capacity=100;
     memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(1u<<FEATURE_OBJECT_EFFECT_CAPACITY,0);
     HOST_CHECK(install()==1&&plan_count==1&&plan[0].site==0x50c894u&&plan[0].feature==FEATURE_GRAPHICS);
     graphics_object_effect_capacity=128;
     puts("Native object effect capacity mixed, expanded LOD and standalone claims PASS");}
    /* A shared post-call corruption must still fail closed when both owners are enabled. */
    memcpy(p,original,0xab0000);reset();enabled_features=config_effective_features(6|(1u<<FEATURE_HIGHFPS)|(1u<<FEATURE_SCENE_MSAA),1);
    b_config_model=b_config_native=b_config_native_smooth=0;ui_scale_percent=100;
    ((u8*)(uintptr_t)PSU_B_POST_SITE)[0]^=1;HOST_CHECK(install()==-1&&protects==0&&failed_feature==FEATURE_GRAPHICS);
    ((u8*)(uintptr_t)PSU_B_POST_SITE)[0]^=1;HOST_CHECK(!memcmp(p,original,0xab0000));
    HOST_CHECK(install()==1);u32 post_count=0;for(u32 i=0;i<plan_count;i++)if(plan[i].site==PSU_B_POST_SITE){HOST_CHECK(plan[i].feature==FEATURE_GRAPHICS);post_count++;}HOST_CHECK(post_count==1);
#ifdef SAMPLE_MIXED
    puts("340 sampled mixed graphics/replay/precision/resolution/scale/debug/input mapped configurations PASS");
#else
    puts("65536 mixed graphics/replay/precision/resolution/scale/debug/input mapped configurations PASS");
#endif
    b_config_model=b_config_native=b_config_native_smooth=0;ui_scale_percent=100;

    memcpy(p,original,0xab0000);reset();enabled_features=6;fail_flush=5;HOST_CHECK(install()==-2);HOST_CHECK(!memcmp(p,original,0xab0000));
    memcpy(p,original,0xab0000);reset();enabled_features=6;*(u8*)(uintptr_t)PSU_TURBO_SITE=0x90;original[PSU_TURBO_SITE-0x400000]=0x90;HOST_CHECK(install()==-1&&protects==0&&!memcmp(p,original,0xab0000));
    memcpy(p,original,0xab0000);reset();enabled_features=8;*(u8*)(uintptr_t)PSU_RENDER_RELEASE_SITE^=1;original[PSU_RENDER_RELEASE_SITE-0x400000]^=1;HOST_CHECK(install()==-1&&protects==0&&!memcmp(p,original,0xab0000));
    memcpy(p,original,0xab0000);reset();enabled_features=32;*(u8*)(uintptr_t)PSU_INPUT_JOYSTICK_RELEASE_SITE^=1;original[PSU_INPUT_JOYSTICK_RELEASE_SITE-0x400000]^=1;HOST_CHECK(install()==-1&&protects==0&&!memcmp(p,original,0xab0000));
    puts("full enabled/disabled/rollback/late signature failure PASS");return 0;
}
'''
def map_pe(path):
    b=Path(path).read_bytes();pe=struct.unpack_from('<I',b,0x3c)[0];opt=pe+24;size=struct.unpack_from('<I',b,opt+56)[0];assert size==0xab0000
    img=bytearray(size);headers=struct.unpack_from('<I',b,opt+60)[0];img[:headers]=b[:headers]
    sec=opt+struct.unpack_from('<H',b,pe+20)[0]
    for i in range(struct.unpack_from('<H',b,pe+6)[0]):
        _,vs,va,rs,raw=struct.unpack_from('<8s4I',b,sec+i*40);img[va:va+rs]=b[raw:raw+rs]
    return img
with tempfile.TemporaryDirectory() as d:
    p=Path(d);c=p/'test.c';c.write_text(head+'\n#include "profiles/aoti_offline.h"\n'+parts+stubs+'\n'+core+includes(*feature_files,'core/feature_install.inc')+legacy+main+extra)
    exe=p/('test.exe' if os.name=='nt' else 'test')
    compiler=os.environ.get('PSU_HOST_CC','clang' if os.name=='nt' else 'cc')
    flags=['-m64'] if os.name=='nt' else []
    if '--build-gate' in sys.argv:
        ids=re.findall(r'^#define\s+(FEATURE_[A-Z_0-9]+)\s+(\d+)\b',read('core/feature_ids.h'),re.M)
        if not ids or len({int(v) for _,v in ids})!=len(ids) or any(not 0<int(v)<32 for _,v in ids):
            raise ValueError('Invalid or duplicate feature ID in build-gate inventory')
        names=[name for name,_ in ids if name!='FEATURE_LIVE_UI_TEST']
        flags+=['-DPSU_BUILD_GATE=1','-DPSU_GATE_FEATURE_IDS='+','.join(names)]
    if os.environ.get('PSU_UI_RESEARCH_TRACE')=='1':flags+=['-DPSU_UI_RESEARCH_TRACE=1']
    if os.environ.get('PSU_DOF_TEST_STARTUP')=='1':flags+=['-DPSU_DOF_TEST_STARTUP=1']
    subprocess.run([compiler,*flags,'-O2','-w']+(['-DSAMPLE_MIXED'] if '--exhaustive' not in sys.argv else [])+['-I',str(ROOT),'-I',str(ROOT/'core'),str(c),'-o',str(exe)],check=True)
    if '--exe' in sys.argv:
        m=p/'image.bin';m.write_bytes(map_pe(sys.argv[sys.argv.index('--exe')+1]));subprocess.run([str(exe),str(m)]+([sys.argv[sys.argv.index('--manifest')+1]] if '--manifest' in sys.argv else [])+([sys.argv[sys.argv.index('--all-manifest')+1]] if '--all-manifest' in sys.argv else []),check=True)
    else:subprocess.run([str(exe)],check=True)
