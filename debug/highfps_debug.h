#ifndef PSU_HIGHFPS_DEBUG_H
#define PSU_HIGHFPS_DEBUG_H
/* Fixed-width, pointer-free snapshot shared by the game owner and UI. */
enum
{
    B_CTL_RATE,
    B_CTL_CAMERA,
    B_CTL_LOD,
    B_CTL_MODEL,
    B_CTL_AUDIT,
    B_CTL_NATIVE,
    B_CTL_LOD_WORLD,
    B_CTL_MATERIAL,
    B_CTL_PARTICLE,
    B_CTL_PARTICLE_MOVE,
    B_CTL_RESET,
    B_CTL_CSD_RESEARCH,
    B_CTL_COUNT
};
enum
{
    B_OPT_CAMERA = 1,
    B_OPT_LOD = 2,
    B_OPT_MODEL = 4,
    B_OPT_AUDIT = 8,
    B_OPT_NATIVE = 16,
    B_OPT_LOD_WORLD = 32,
    B_OPT_MATERIAL = 64,
    B_OPT_PARTICLE = 128,
    B_OPT_PARTICLE_MOVE = 256,
    B_OPT_CSD_RESEARCH = 512
};
enum
{
    B_STATUS_UNAVAILABLE,
    B_STATUS_NATIVE,
    B_STATUS_SUSPENDED,
    B_STATUS_WARMUP,
    B_STATUS_ARMED,
    B_STATUS_FAILED
};
typedef struct PsuHighFPSDebug
{
    unsigned int available, live, requested_rate, native_rate, flags, selected, pending, state;
    unsigned int completed, late, guard, lod_applied, lod_rejected, model_rigid, model_palette;
    unsigned int native_attempt[3], native_pass[3], native_mismatch[3];
    unsigned int native_published, native_matched, native_used, native_rebuilt;
    char failure[64];
    unsigned int lod_world_applied, lod_world_rejected;
    unsigned int cadence_native_late, cadence_extra_late;
    unsigned int material_uv_applied, material_uv_rejected;
    unsigned int particle_ordinary, particle_extra, particle_matched, particle_changed, particle_unknown;
    unsigned int particle_move_applied, particle_move_rejected;
    unsigned int particle_verified_updates, particle_unverified_scopes;
    unsigned int material_curve_verified, material_curve_mismatch, material_curve_applied;
} PsuHighFPSDebug;
#endif
