/* Dormant checked AOTI online adapter. Shared match/patch_call own all writes. */
#include "audio_online.h"
static const struct {u32 site;const char *bytes;u32 length;} online_spatial_guards[]={
#define G(va,b) {va,b,sizeof(b)-1}
#include "audio_online_guards.inc"
#undef G
};
static const struct {u32 site;u8 bytes[5];} online_spatial_sites[]={
    {0x75386f,{0x8b,0xce,0xff,0x52,0x0c}},
    {0x753cfe,{0x8b,0xcf,0xff,0x50,0x0c}},
    {0x753de5,{0x8b,0xcf,0xff,0x52,0x0c}},
    {0x754313,{0x8b,0xcf,0xff,0x52,0x0c}},
    {0x754428,{0x8b,0xcf,0xff,0x52,0x0c}},
    {PSU_ONLINE_SPATIAL_SUBMIT,{0xe8,0xda,0x8a,0x05,0x00}},
    {PSU_ONLINE_START_SITE,{0xe8,0xb3,0x7c,0x05,0x00}},
    {PSU_ONLINE_STOP_SITE,{0xe8,0xda,0x66,0x05,0x00}},
    {PSU_ONLINE_TICK_SITE,{0xe9,0x06,0x67,0x05,0x00}}
};
static int prepare_online_spatial(const u32 targets[9]){
    for(u32 i=0;i<COUNT(online_spatial_guards);++i)
        if(!match(online_spatial_guards[i].site,(const u8*)online_spatial_guards[i].bytes,online_spatial_guards[i].length))return -1;
    for(u32 i=0;i<COUNT(online_spatial_sites);++i)
        if(!targets[i]||!match(online_spatial_sites[i].site,online_spatial_sites[i].bytes,5))return -1;
    for(u32 i=0;i<COUNT(online_spatial_sites);++i){
        u32 site=online_spatial_sites[i].site;
        if(site==PSU_ONLINE_TICK_SITE){
            u8 bytes[5]={0xe9};encode_u32(bytes+1,targets[i]-site-5);
            if(!stage_patch(site,bytes,5))return -1;
        }else if(!patch_call(site,targets[i]))return -1;
    }
    return 1;
}
