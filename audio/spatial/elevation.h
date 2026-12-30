#ifndef PSU_AUDIO_ELEVATION_H
#define PSU_AUDIO_ELEVATION_H
/* Preserve native azimuth and radial distance; restore world-up elevation.
   No change for flat, zero-length, or malformed inputs. */
typedef struct
{
    float x, y, z;
} psu_spatial_vec;
static inline int psu_spatial_finite(double v)
{
    return v >= -3.4028234663852886e38 && v <= 3.4028234663852886e38;
}
/* All callers supply nonnegative operands. Avoid the CRT errno fallback in
   the freestanding x86 proxy; host fixtures use the ordinary builtin. */
static inline double psu_spatial_sqrt(double v)
{
#if defined(_M_IX86) && defined(__clang__)
    double r;
    __asm__("fsqrt" : "=t"(r) : "0"(v));
    return r;
#else
    return __builtin_sqrt(v);
#endif
}
static inline int psu_spatial_elevate(psu_spatial_vec* native, const psu_spatial_vec* source,
                                      const psu_spatial_vec* origin)
{
    if (!native || !source || !origin || native->y != 0.f)
        return 0;
    if (!psu_spatial_finite(native->x) || !psu_spatial_finite(native->z) || !psu_spatial_finite(source->x) ||
        !psu_spatial_finite(source->y) || !psu_spatial_finite(source->z) || !psu_spatial_finite(origin->x) ||
        !psu_spatial_finite(origin->y) || !psu_spatial_finite(origin->z))
        return 0;
    double dx = (double)source->x - origin->x, dy = (double)source->y - origin->y, dz = (double)source->z - origin->z;
    if (dy == 0.)
        return 0;
    double h2 = dx * dx + dz * dz, r2 = (double)native->x * native->x + (double)native->z * native->z;
    if (r2 == 0.)
        return 0;
    double total = h2 + dy * dy;
    double horizontal = psu_spatial_sqrt(h2 / total), y = psu_spatial_sqrt(r2 / total) * dy;
    if (!psu_spatial_finite(y))
        return 0;
    native->x = (float)(native->x * horizontal);
    native->y = (float)y;
    native->z = (float)(native->z * horizontal);
    return 1;
}
#endif
