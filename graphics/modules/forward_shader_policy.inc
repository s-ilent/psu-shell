/* Compile-time forward variant of the same material equation. The three
 * scene-copy receivers cannot produce original colour independently. */
enum {FW_SHADER_COUNT=15};
static const char*const fw_shader_entries[FW_SHADER_COUNT]={
    "LitAOReplacePS","LitMaterialAOReplacePS",
    "WorldFixedColourAO","WorldFixedTextureAO","WorldFixedTwoStageAO",
    "NativeNAO","NativeT1NAO","BakedC1T0AO","BakedC2T0AO","BakedT1AO",
    "BakedT1StrictAO","BakedInvertedAO","BakedTerrainAO","BakedCallbackAO","BakedCallbackDesertAO"
};
static u32 fw_shader_index(u32 kind){
    static const unsigned char map[RP_KIND_COUNT]={0,1,255,255,255,2,3,4,5,6,7,8,9,10,12,11,12,9,13,14,9};
    if(kind>=RP_KIND_COUNT||map[kind]>=FW_SHADER_COUNT)return FW_SHADER_COUNT;
    return map[kind];
}
