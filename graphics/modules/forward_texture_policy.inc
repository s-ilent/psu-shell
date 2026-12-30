#ifndef FW_TEXTURE_POLICY_INCLUDED
#define FW_TEXTURE_POLICY_INCLUDED
/* Managed allocation provenance is not a proof of universal immutability.
 * These gates are for the guarded experimental native-write-barrier path. */
#define FW_TEXTURE_MAGIC 0x46575431u
typedef struct {u32 magic,generation;} FWTextureTag;
static int fw_texture_desc(u32 type,u32 usage,u32 pool,u32 w,u32 h){
    return type==3&&usage==0&&pool==1&&w&&h;
}
static int fw_texture_tag_valid(const FWTextureTag*t,u32 bytes,u32 generation){
    return bytes==sizeof(*t)&&t->magic==FW_TEXTURE_MAGIC&&t->generation==generation;
}
static u32 fw_lit_texture_mask(u32 combiner,u32 third){
    if(combiner>3)return 0;
    return 1u|((combiner==1||combiner==3)?2u:0u)|(third?4u:0u);
}
static u32 fw_world_texture_mask(u32 mode){return mode==0?0:mode==1?1:mode==2?3:~0u;}
#endif
