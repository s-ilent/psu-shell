/* Read only the first mapped PE header page. Identity is a layout candidate,
 * not authentication; every enabled native adapter must still verify its ABI.
 * Keep original PSU slots explicit until reference executables are supplied.
 * PSUC is the newer supplied Clementine revision, not an older AOTI-era build. */
typedef enum {
    PSU_EXEC_UNKNOWN, PSU_EXEC_AOTI_OFFLINE, PSU_EXEC_AOTI_ONLINE,
    PSU_EXEC_PSUC, PSU_EXEC_PSU_OFFLINE, PSU_EXEC_PSU_ONLINE
} PsuExecutable;
static u32 pe_id_u16(const u8 *p){return (u32)p[0]|((u32)p[1]<<8);}
static u32 pe_id_u32(const u8 *p){return pe_id_u16(p)|(pe_id_u16(p+2)<<16);}
static PsuExecutable psu_identify_executable(const u8 *header,u32 length,u32 base){
    u32 p,size,entry,stamp,sections;
    if(!header||length<64||base!=PSU_IMAGE_BASE||pe_id_u16(header)!=0x5a4d)return PSU_EXEC_UNKNOWN;
    p=pe_id_u32(header+60);
    if(p<64||length<84||p>length-84)return PSU_EXEC_UNKNOWN;
    header+=p;
    if(pe_id_u32(header)!=0x4550||pe_id_u16(header+4)!=0x14c||
       pe_id_u16(header+20)<60||pe_id_u16(header+24)!=0x10b||
       pe_id_u32(header+52)!=base)return PSU_EXEC_UNKNOWN;
    size=pe_id_u32(header+80);entry=pe_id_u32(header+40);
    stamp=pe_id_u32(header+8);sections=pe_id_u16(header+6);
    /* Preserve the existing patched offline layout admission policy. */
    if(size==PSU_IMAGE_SIZE)return PSU_EXEC_AOTI_OFFLINE;
    if(size==0x8be000&&entry==0x3ccb46&&stamp==0x4920ec95&&sections==9)return PSU_EXEC_AOTI_ONLINE;
    if(size==0x8f5000&&entry==0x3f9b16&&stamp==0x4fdef33a&&sections==8)return PSU_EXEC_PSUC;
    return PSU_EXEC_UNKNOWN;
}
static const char *psu_executable_name(PsuExecutable id){
    switch(id){
    case PSU_EXEC_AOTI_OFFLINE:return "aoti-offline-layout";
    case PSU_EXEC_AOTI_ONLINE:return "aoti-online-reference";
    case PSU_EXEC_PSUC:return "psuc-supplied-layout";
    case PSU_EXEC_PSU_OFFLINE:return "psu-offline";
    case PSU_EXEC_PSU_ONLINE:return "psu-online-reference";
    default:return "unknown";
    }
}
/* A new profile gets no native consumers until individually verified. */
static u32 psu_executable_capabilities(PsuExecutable id){
    switch(id){
    case PSU_EXEC_AOTI_OFFLINE:return ~0u;
#ifdef PSU_ENABLE_ONLINE_SPATIAL
    case PSU_EXEC_AOTI_ONLINE:return (1u<<FEATURE_SPATIAL_ELEVATION)|(1u<<FEATURE_AUDIO_DIAGNOSTICS);
#endif
    case PSU_EXEC_PSUC:
#ifdef PSU_PRESENT_PRECISION
        return (1u<<FEATURE_RENDER)|(1u<<FEATURE_PRESENT_PRECISION);
#else
        return 1u<<FEATURE_RENDER;
#endif
    default:return 0;
    }
}

/* Reject unsupported requests before deriving dependencies, then filter the
 * expansion too. An unsupported HighFPS request must not install a supported
 * render lifecycle by accident. Null expansion is for already-expanded tests. */
typedef u32 (*PsuFeatureExpand)(u32 requested,int has_overlay);
static u32 psu_effective_requested_features(PsuExecutable id,u32 requested,int has_overlay,PsuFeatureExpand expand){
    u32 supported=requested&psu_executable_capabilities(id);
#if defined(PSU_DOF_TEST_STARTUP) && PSU_DOF_TEST_STARTUP
    /* Test-only request; never derive renderer dependencies for other layouts. */
    if (id==PSU_EXEC_AOTI_OFFLINE && expand) supported |= 1u<<FEATURE_LIVE_GRAPHICS_TEST;
#endif
    return (expand?expand(supported,has_overlay):supported)&psu_executable_capabilities(id);
}
