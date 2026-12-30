#ifndef PSU_SHADOW_CAPACITY_H
#define PSU_SHADOW_CAPACITY_H
/* Research candidate. No registration or game hooks yet. Call only at the
 * native setup boundary, before the shadow surfaces are bound or consumed.
 * Existing native globals retain ownership; the published texture is an alias.
 */
#if defined(_WIN32) && defined(_M_IX86)
#define SC_CALL __stdcall
#elif defined(_WIN32) && defined(__i386__)
#define SC_CALL __attribute__((stdcall))
#else
#define SC_CALL
#endif
/* D3D9 ABI subset. Verified against the SDK in tests/shadow_capacity_abi.c. */
typedef unsigned int sc_u32;
typedef struct {sc_u32 format,type,usage,pool,multisample,quality,width,height;} ScDesc;
typedef struct {sc_u32 prefix[22],max_width,max_height,tail[52];} ScCaps;
typedef struct {void **texture,**depth,**surface,**published;} ScSlots;
typedef struct {void *texture,*depth,*surface;} ScPair;
typedef enum {SC_STOCK,SC_APPLIED,SC_INVALID,SC_SOURCE,SC_CAPS,SC_TEXTURE,SC_DEPTH,SC_SURFACE,SC_DESC,SC_STALE} ScStatus;
typedef struct {ScStatus status;sc_u32 size;} ScResult;
typedef int (SC_CALL *ScGetDesc)(void*,ScDesc*);
typedef int (SC_CALL *ScGetLevelDesc)(void*,sc_u32,ScDesc*);
typedef int (SC_CALL *ScGetSurface)(void*,sc_u32,void**);
typedef int (SC_CALL *ScGetCaps)(void*,ScCaps*);
typedef int (SC_CALL *ScCreateTexture)(void*,sc_u32,sc_u32,sc_u32,sc_u32,sc_u32,sc_u32,void**,void**);
typedef int (SC_CALL *ScCreateDepth)(void*,sc_u32,sc_u32,sc_u32,sc_u32,sc_u32,int,void**,void**);
typedef sc_u32 (SC_CALL *ScRelease)(void*);
#define SC_METHOD(p,slot,type) ((type)(*(void***)(p))[slot])
static inline ScResult sc_result(ScStatus status,sc_u32 size){ScResult r={status,size};return r;}
static inline int sc_valid_size(sc_u32 size){return size==1024||size==2048||size==4096;}
static inline void sc_release(void *p){if(p)SC_METHOD(p,2,ScRelease)(p);}
static inline void sc_release_pair(ScPair p){sc_release(p.surface);sc_release(p.depth);sc_release(p.texture);}
static inline int sc_desc(void *p,ScDesc *d){return p&&SC_METHOD(p,12,ScGetDesc)(p,d)>=0;}
static inline int sc_desc_matches(const ScDesc *d,sc_u32 size,sc_u32 format,sc_u32 usage){
    return d->width==size&&d->height==size&&d->format==format&&d->type==1&&d->usage==usage&&!d->pool&&!d->multisample&&!d->quality;
}
static inline int sc_distinct_slots(ScSlots s){
    return s.texture&&s.depth&&s.surface&&s.published&&s.texture!=s.depth&&s.texture!=s.surface&&s.texture!=s.published&&s.depth!=s.surface&&s.depth!=s.published&&s.surface!=s.published;
}
static inline int sc_same_slots(ScSlots s,ScPair p){return *s.texture==p.texture&&*s.depth==p.depth&&*s.surface==p.surface&&*s.published==p.texture;}
/* Preserve the native complete pair on EVERY allocation/descriptor failure.
 * Request 4096 falls straight back to 1024, not a hidden intermediate preset.
 * Do not call on incomplete source resources or after rendering begins.
 */
static inline ScResult sc_replace_pair(void *device,ScSlots slots,sc_u32 requested){
    ScPair old,next={0,0,0};ScDesc color,depth,level,candidate;ScCaps caps;void *source_level=0;ScStatus failure=SC_SOURCE;
    if(!sc_valid_size(requested))return sc_result(SC_INVALID,0);
    if(requested==1024)return sc_result(SC_STOCK,1024); /* strict disabled no-op */
    if(!device||!sc_distinct_slots(slots))return sc_result(SC_SOURCE,0);
    old.texture=*slots.texture;old.depth=*slots.depth;old.surface=*slots.surface;
    if(!old.texture||!old.depth||!old.surface||old.texture==old.depth||old.texture==old.surface||old.depth==old.surface||!sc_same_slots(slots,old))return sc_result(SC_SOURCE,0);
    if(!sc_desc(old.surface,&color)||!sc_desc(old.depth,&depth)||
       (color.format!=111&&color.format!=114)||!sc_desc_matches(&color,1024,color.format,1)||!sc_desc_matches(&depth,1024,depth.format,2)||!depth.format||
       SC_METHOD(old.texture,17,ScGetLevelDesc)(old.texture,0,&level)<0||!sc_desc_matches(&level,1024,color.format,1))return sc_result(SC_SOURCE,0);
    /* GetSurfaceLevel owns a temporary reference. Verify the published surface
       really belongs to the texture, then drop only the temporary reference. */
    {int hr=SC_METHOD(old.texture,18,ScGetSurface)(old.texture,0,&source_level);int same=source_level==old.surface;sc_release(source_level);if(hr<0||!same)return sc_result(SC_SOURCE,0);}
    if(SC_METHOD(device,7,ScGetCaps)(device,&caps)<0||caps.max_width<requested||caps.max_height<requested)return sc_result(SC_CAPS,1024);
    failure=SC_TEXTURE;
    if(SC_METHOD(device,23,ScCreateTexture)(device,requested,requested,1,1,color.format,0,&next.texture,0)<0||!next.texture)goto fail;
    failure=SC_DEPTH;
    if(SC_METHOD(device,29,ScCreateDepth)(device,requested,requested,depth.format,0,0,1,&next.depth,0)<0||!next.depth)goto fail;
    failure=SC_SURFACE;
    if(SC_METHOD(next.texture,18,ScGetSurface)(next.texture,0,&next.surface)<0||!next.surface)goto fail;
    failure=SC_DESC;
    if(!sc_desc(next.surface,&candidate)||!sc_desc_matches(&candidate,requested,color.format,1)||
       !sc_desc(next.depth,&candidate)||!sc_desc_matches(&candidate,requested,depth.format,2)||
       SC_METHOD(next.texture,17,ScGetLevelDesc)(next.texture,0,&candidate)<0||!sc_desc_matches(&candidate,requested,color.format,1))goto fail;
    /* Single native render thread, no draw in flight. Revalidate the slots
       before publication; no persistent plugin references survive success. */
    failure=SC_STALE;
    if(!sc_same_slots(slots,old))goto fail;
    *slots.texture=next.texture;*slots.depth=next.depth;*slots.surface=next.surface;*slots.published=next.texture;
    sc_release_pair(old);
    return sc_result(SC_APPLIED,requested);
fail:
    sc_release_pair(next);
    return sc_result(failure,failure==SC_STALE?0:1024);
}
/* Original 24 transformed diffuse vertices draw four one-texel border strips.
 * Coordinate codes: zero, near border, far border, edge. Preserve near border
 * width in texels, not a scale of the whole original geometry. */
typedef struct {float x,y,z,rhw;sc_u32 color;} ScVertex;
static const unsigned char sc_border_xy[24][2]={
    {0,0},{3,0},{0,1},{3,0},{0,1},{3,1},
    {0,0},{1,0},{0,3},{1,0},{0,3},{1,3},
    {0,2},{3,2},{0,3},{3,2},{0,3},{3,3},
    {2,0},{3,0},{2,3},{3,0},{2,3},{3,3}
};
static inline int sc_resize_border(const ScVertex *in,ScVertex *out,sc_u32 size,float border){
    sc_u32 i;float from[4]={0,border,1024.0f-border,1024.0f},to[4]={0,border,(float)size-border,(float)size};
    if(!in||!out||!sc_valid_size(size)||!(border>0&&border<512))return 0;
    for(i=0;i<24;++i)if(in[i].x!=from[sc_border_xy[i][0]]||in[i].y!=from[sc_border_xy[i][1]]||in[i].z!=-1.f||in[i].rhw!=1.f||in[i].color!=0xffffffffu)return 0;
    for(i=0;i<24;++i){out[i]=in[i];out[i].x=to[sc_border_xy[i][0]];out[i].y=to[sc_border_xy[i][1]];}
    return 1;
}
#undef SC_METHOD
#undef SC_CALL
#endif
