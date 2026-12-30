#ifndef PSU_GRAPHICS_LIVE_H
#define PSU_GRAPHICS_LIVE_H
/* Optical bloom is the only product graph. The retired graph is host-test only. */
#ifndef PSU_BLOOM_TEST_LEGACY
#define PSU_BLOOM_TEST_LEGACY 0
#endif
#define PSU_BLOOM_OPTICAL (!PSU_BLOOM_TEST_LEGACY)
/* One bounded request per native frame. Values are integers to keep the
 * MSVC C / GNU C++ bridge stable. No patch writes or config persistence. */
enum
{
    GL_MSAA,
    GL_CUTOUT,
    GL_LIGHT,
    GL_BLOOM,
    GL_AO,
    GL_SOFT,
    GL_GRADE,
    GL_SDF,
    GL_AO_PHASES,
    GL_BLOOM_STRENGTH,
    GL_BLOOM_THRESHOLD,
    GL_BLOOM_VIEW,
    GL_CAPTURE,
    GL_BLOOM_KNEE,
    GL_BLOOM_PEAK,
    GL_BLOOM_SPREAD,
    GL_BLOOM_COARSE,
    GL_BLOOM_LEVELS,
    GL_GRADE_GAMMA,
    GL_GRADE_SAT,
    GL_NATIVE_SCENE,
    GL_NATIVE_OBJECT,
    GL_MATERIAL_ID,
    GL_MATERIAL_LIGHT,
    GL_DOF_MODE,
    GL_DOF_RADIUS,
    GL_DOF_PROFILE,
    GL_GLOW_GAIN,
    GL_GLARE_SHAPE,
    GL_FORWARD,
    GL_COUNT
};
#define GL_BIT(a) (1u << (a))
#define GL_BLOOM_TUNING                                                                                                \
    (GL_BIT(GL_BLOOM_KNEE) | GL_BIT(GL_BLOOM_PEAK) | GL_BIT(GL_BLOOM_SPREAD) | GL_BIT(GL_BLOOM_COARSE) |               \
     GL_BIT(GL_BLOOM_LEVELS))
#define GL_OPTICAL_TUNING (GL_BIT(GL_GLOW_GAIN) | GL_BIT(GL_GLARE_SHAPE))
#define GL_GRADE_TUNING (GL_BIT(GL_GRADE_GAMMA) | GL_BIT(GL_GRADE_SAT))
/* Synchronous overlay borrows only; never persist or publish pointer values. */
enum { DB_GEOMETRY, DB_AO_RAW, DB_AO_FILTERED, DB_GLOW, DB_BLOOM, DB_GLARE, DB_COUNT };
typedef struct { void* texture; unsigned width, height; } PsuGraphicsBuffer;
typedef struct
{
    PsuGraphicsBuffer buffers[DB_COUNT];
    unsigned glow_captures, glow_uses, glow_bypass, glow_departures;
    unsigned available, faults, pending, capturing, pack_count, ms_proven, ssaa_supported;
    unsigned value[GL_COUNT];
    unsigned ms_frames, bloom_runs, lit_draws, ao_runs, soft_draws, grade_runs, sdf_draws, material_masks,
        material_draws, material_lit_draws, dof_runs, dof_skips, dof_actual;
    unsigned forward_queued, forward_draws, forward_baseline, forward_lost;
} PsuGraphicsLive;
static int gl_value_valid(unsigned a, unsigned v)
{
    if (a >= GL_COUNT)
        return 0;
    if (a == GL_MSAA)
        return v == 0 || v == 2 || v == 4 || v == 8;
    if (a == GL_AO_PHASES)
        return v == 1 || v == 2 || v == 4;
    if (a == GL_BLOOM_STRENGTH)
        return v <= 100;
    if (a == GL_BLOOM_THRESHOLD)
        return v <= 100;
    if (a == GL_BLOOM_VIEW)
        return v <= 3; /* raw authored glow diagnostic */
    if (a == GL_CAPTURE)
        return v == 1;
    if (a == GL_BLOOM_KNEE || a == GL_BLOOM_PEAK || a == GL_BLOOM_COARSE)
        return v <= 100;
    if (a == GL_BLOOM_SPREAD)
        return v >= 25 && v <= 300;
    if (a == GL_BLOOM_LEVELS)
        return v <= 7;
    if (a == GL_GRADE_GAMMA)
        return v >= 100 && v <= 300;
    if (a == GL_GRADE_SAT)
        return v <= 150;
    if (a == GL_NATIVE_SCENE || a == GL_NATIVE_OBJECT)
        return v <= 2;
    if (a == GL_DOF_MODE)
        return v <= 3;
    if (a == GL_DOF_RADIUS)
        return v >= 2 && v <= 32;
    if (a == GL_GLOW_GAIN)
        return v <= 800;
    if (a == GL_GLARE_SHAPE)
        return v <= 100;
    return v <= 1;
}
static int gl_request_valid(unsigned a, unsigned v, unsigned available)
{
    return gl_value_valid(a, v) && (available & GL_BIT(a)) != 0;
}
#endif
