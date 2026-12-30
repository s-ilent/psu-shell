#ifndef PSU_INSTALL_DEPENDENCY_H
#define PSU_INSTALL_DEPENDENCY_H
#include "feature_ids.h"
#define INSTALL_BIT(id) (1u<<(id))
#define INSTALL_GRAPHICS_GROUP (INSTALL_BIT(FEATURE_GRAPHICS)|GRAPHICS_POLICY_MASK|INSTALL_BIT(FEATURE_LIVE_GRAPHICS_TEST)|INSTALL_BIT(FEATURE_EXTENDED_DETAIL)|INSTALL_BIT(FEATURE_EXTENDED_LOD)|INSTALL_BIT(FEATURE_OBJECT_EFFECT_CAPACITY))
/* One source of truth for hard dependencies. Each consumer bit in a row
 * requires ALL of its prerequisites. Optional debug preparation and the
 * shared timing owner are explicit policies below, not hard edges. */
typedef struct {u32 consumers,requires;} InstallDependency;
static const InstallDependency install_dependencies[]={
    {INSTALL_BIT(FEATURE_MODERN_CONTROLLER),INSTALL_BIT(FEATURE_INPUT)},
    {INSTALL_BIT(FEATURE_HIGHFPS),INSTALL_BIT(FEATURE_RENDER)|INSTALL_BIT(FEATURE_TIMING)},
    {INSTALL_BIT(FEATURE_SCENE_PRECISION)|INSTALL_BIT(FEATURE_PRESENT_PRECISION),INSTALL_BIT(FEATURE_RENDER)},
    {INSTALL_BIT(FEATURE_CUTOUT_AA),INSTALL_BIT(FEATURE_SCENE_MSAA)},
    {INSTALL_BIT(FEATURE_LIVE_AO)|INSTALL_BIT(FEATURE_SOFT_PARTICLES),INSTALL_BIT(FEATURE_PER_PIXEL)},
    /* #238 grades independently of scene and presentation precision. */
    {INSTALL_BIT(FEATURE_EXTENDED_DETAIL)|INSTALL_BIT(FEATURE_EXTENDED_LOD)|INSTALL_BIT(FEATURE_OBJECT_EFFECT_CAPACITY),INSTALL_BIT(FEATURE_GRAPHICS)},
    {GRAPHICS_POLICY_MASK,INSTALL_BIT(FEATURE_GRAPHICS)|INSTALL_BIT(FEATURE_RENDER)},
#if defined(PSU_DOF_TEST_STARTUP) && PSU_DOF_TEST_STARTUP
    {INSTALL_BIT(FEATURE_LIVE_GRAPHICS_TEST),INSTALL_BIT(FEATURE_GRAPHICS)|INSTALL_BIT(FEATURE_RENDER)},
#else
    {INSTALL_BIT(FEATURE_LIVE_GRAPHICS_TEST),INSTALL_BIT(FEATURE_GRAPHICS)|INSTALL_BIT(FEATURE_RENDER)|INSTALL_BIT(FEATURE_DEBUG)},
#endif
    {INSTALL_BIT(FEATURE_LIVE_UI_TEST),INSTALL_BIT(FEATURE_UI)|INSTALL_BIT(FEATURE_DEBUG)},
};
#define INSTALL_DEPENDENCY_COUNT (sizeof(install_dependencies)/sizeof(install_dependencies[0]))
static u32 install_expand(u32 requested,int has_overlay)
{
    u32 before;
    requested&=~INSTALL_BIT(FEATURE_LIVE_UI_TEST);
    if(has_overlay&&(requested&INSTALL_BIT(FEATURE_DEBUG))){
        requested|=INSTALL_BIT(FEATURE_RENDER)|INSTALL_BIT(FEATURE_TIMING)|
                   INSTALL_BIT(FEATURE_GRAPHICS)|INSTALL_BIT(FEATURE_LIVE_GRAPHICS_TEST);
        if(requested&INSTALL_BIT(FEATURE_UI))requested|=INSTALL_BIT(FEATURE_LIVE_UI_TEST);
    }
#if !defined(PSU_DOF_TEST_STARTUP) || !PSU_DOF_TEST_STARTUP
    else requested&=~INSTALL_BIT(FEATURE_LIVE_GRAPHICS_TEST);
#endif
    do{
        before=requested;
        for(u32 j=0;j<INSTALL_DEPENDENCY_COUNT;++j)
            if(requested&install_dependencies[j].consumers)requested|=install_dependencies[j].requires;
    }while(before!=requested);
    return requested;
}
/* Rebuild on the already expanded mask, never re-expand a rejected owner.
 * Timing-only has no Turbo policy bit but shares the Turbo native owner.
 * Debug UI itself needs render/timing; its graphics controls are optional.
 * A non-16:9 aspect override shares the UI scene-camera owner. */
static u32 install_prune(u32 effective,u32 rejected,int aspect_requires_ui)
{
    u32 remove=rejected,before;
    if((remove&INSTALL_BIT(FEATURE_UI))&&aspect_requires_ui)remove|=INSTALL_BIT(FEATURE_RESOLUTION);
    if(remove&INSTALL_BIT(FEATURE_TURBO))remove|=INSTALL_BIT(FEATURE_TIMING);
    do{
        before=remove;
        if(remove&(INSTALL_BIT(FEATURE_RENDER)|INSTALL_BIT(FEATURE_TIMING)))remove|=INSTALL_BIT(FEATURE_DEBUG);
        for(u32 j=0;j<INSTALL_DEPENDENCY_COUNT;++j)
            if(remove&install_dependencies[j].requires)remove|=install_dependencies[j].consumers;
    }while(before!=remove);
    effective&=~remove;
    /* Graphics patch-only quality policies may survive lost rendering.
       Otherwise drop its now-orphaned lifecycle registration. */
    if((remove&INSTALL_BIT(FEATURE_RENDER))&&!(effective&(INSTALL_GRAPHICS_GROUP&~INSTALL_BIT(FEATURE_GRAPHICS))))
        effective&=~INSTALL_BIT(FEATURE_GRAPHICS);
    return effective;
}
#endif
