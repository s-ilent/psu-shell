#ifndef PSU_FEATURE_IDS_H
#define PSU_FEATURE_IDS_H
#define FEATURE_UI 1
#define FEATURE_TURBO 2
#define FEATURE_RENDER 3
#define FEATURE_TIMING 4
#define FEATURE_INPUT 5
#define FEATURE_DEBUG 6
#define FEATURE_RESOLUTION 7
#define FEATURE_HIGHFPS 8            /* Track B; Track C reserves 12. */
#define FEATURE_MODERN_CONTROLLER 9  /* Track D policy; shared input owner. */
#define FEATURE_SPATIAL_ELEVATION 10 /* Track H: native source elevation */
#define FEATURE_AUDIO_DIAGNOSTICS 11 /* Track H: bounded backend acceptance receipts */
#define FEATURE_SCENE_PRECISION 12   /* Track C */
#define FEATURE_PRESENT_PRECISION 13 /* Track C presentation policy */
#define FEATURE_MESH_FILTER 14       /* Track C: scoped mesh anisotropy */
#define FEATURE_SCENE_MSAA 16
#define FEATURE_CUTOUT_AA 17
#define FEATURE_PER_PIXEL 18
#define FEATURE_BLOOM 19
#define FEATURE_GRAPHICS_CAPTURE 20
#define FEATURE_LIVE_AO 21
#define FEATURE_SOFT_PARTICLES 22
#define FEATURE_DISPLAY_GRADE 23
#define FEATURE_SDF_FONT 25
#define FEATURE_LIVE_GRAPHICS_TEST 26     /* dormant graphics hooks for in-game comparisons */
#define FEATURE_EXTENDED_DETAIL 27        /* native effect and distance overrides */
#define FEATURE_EXTENDED_LOD 28           /* native model limit overrides */
#define FEATURE_LIVE_UI_TEST 29           /* derived only: debug frontend + UI, no INI key */
#define FEATURE_OBJECT_EFFECT_CAPACITY 30 /* derived only: larger native effect tracking table */
#define FEATURE_AUDIO 31                  /* derived: speaker compatibility and startup effects gain */
#define FEATURE_GRAPHICS 15 /* sole owner of graphics native patch sites */
#define GRAPHICS_POLICY_MASK                                                                                           \
    ((1u << FEATURE_SCENE_PRECISION) | (1u << FEATURE_MESH_FILTER) | (1u << FEATURE_SCENE_MSAA) |                      \
     (1u << FEATURE_CUTOUT_AA) | (1u << FEATURE_PER_PIXEL) | (1u << FEATURE_BLOOM) |                                   \
     (1u << FEATURE_GRAPHICS_CAPTURE) | (1u << FEATURE_LIVE_AO) | (1u << FEATURE_SOFT_PARTICLES) |                     \
     (1u << FEATURE_DISPLAY_GRADE) | (1u << FEATURE_SDF_FONT))
#define FEATURE_DEFAULT_MASK ((1u << FEATURE_UI) | (1u << FEATURE_TURBO) | (1u << FEATURE_MODERN_CONTROLLER) | \
                              (1u << FEATURE_MESH_FILTER) | (1u << FEATURE_SCENE_MSAA) | (1u << FEATURE_CUTOUT_AA))
#endif
