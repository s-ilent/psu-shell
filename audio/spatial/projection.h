#ifndef PSU_SPATIAL_PROJECTION_H
#define PSU_SPATIAL_PROJECTION_H
#include "elevation.h"

/* Reconstruct the native upright listener convention without the lossy
 * angle/distance WORD round trip. The original encoder still admits/culls
 * new voices. Preserve its distance multiplier and units (255/400 * .05).
 * A degenerate horizontal look vector has no defined yaw: use native fallback. */
static inline int psu_spatial_project(psu_spatial_vec* out, const psu_spatial_vec* source,
                                      const psu_spatial_vec* origin, const psu_spatial_vec* look, float factor)
{
    if (!out || !source || !origin || !look || !psu_spatial_finite(factor) || factor < 0.f)
        return 0;
    if (!psu_spatial_finite(source->x) || !psu_spatial_finite(source->y) || !psu_spatial_finite(source->z) ||
        !psu_spatial_finite(origin->x) || !psu_spatial_finite(origin->y) || !psu_spatial_finite(origin->z) ||
        !psu_spatial_finite(look->x) || !psu_spatial_finite(look->y) || !psu_spatial_finite(look->z))
        return 0;
    double dx = (double)source->x - origin->x, dy = (double)source->y - origin->y, dz = (double)source->z - origin->z;
    double lx = (double)look->x - origin->x, lz = (double)look->z - origin->z;
    double squared = dx * dx + dy * dy + dz * dz, horizontal = lx * lx + lz * lz;
    if (!psu_spatial_finite(squared) || !(squared * factor < 10485760000.0) || !(horizontal > 0.0))
        return 0;
    double inv = 1.0 / psu_spatial_sqrt(horizontal),
           scale = psu_spatial_sqrt((double)factor) * (255.0 / 400.0) * 0.05000000074505806;
    psu_spatial_vec result = {(float)((dx * lz - dz * lx) * inv * scale), (float)(dy * scale),
                              (float)(-(dx * lx + dz * lz) * inv * scale)};
    if (!psu_spatial_finite(result.x) || !psu_spatial_finite(result.y) || !psu_spatial_finite(result.z))
        return 0;
    *out = result;
    return 1;
}
#endif
