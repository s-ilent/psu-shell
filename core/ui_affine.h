#ifndef PSU_UI_AFFINE_H
#define PSU_UI_AFFINE_H

/* Coordinate math only. Callers must prove native owner provenance and decide
   whether a raster is admitted. Source and destination anchors are explicit:
   no division by the difference between raster and reference dimensions. */
typedef struct
{
    float source, destination, scale;
} UiAffineAxis;

typedef struct
{
    UiAffineAxis x, y;
} UiAffine;

static inline float ui_affine_forward_axis(UiAffineAxis a, float p)
{
    return a.destination + (p - a.source) * a.scale;
}

static inline float ui_affine_inverse_axis(UiAffineAxis a, float p)
{
    return a.source + (p - a.destination) / a.scale;
}

/* Fit the 1280x720 reference within either aspect, then apply user scale.
   This is a candidate policy, not permission to admit new native modes. */
static inline float ui_affine_fit_scale(unsigned w, unsigned h, unsigned percent)
{
    float sx, sy;
    if (w < 1280 || h < 720 || w > 7680 || h > 4320 || percent < 50 || percent > 100)
        return 0.0f;
    sx = (float)w / 1280.0f;
    sy = (float)h / 720.0f;
    return (sx < sy ? sx : sy) * ((float)percent / 100.0f);
}

/* Both world-relative/native physical anchors and logical-canvas anchors
   use this constructor. A physical anchor has source == destination;
   a virtual-canvas anchor generally does not. Reject invalid candidates
   without publishing a partial mapping. Off-screen anchors are legitimate. */
static inline int ui_affine_make(UiAffine* out, unsigned w, unsigned h, unsigned percent, float sx, float sy, float dx,
                                 float dy)
{
    float scale = ui_affine_fit_scale(w, h, percent);
    if (!out || !scale || !(sx >= -100000.0f && sx <= 100000.0f) || !(sy >= -100000.0f && sy <= 100000.0f) ||
        !(dx >= -100000.0f && dx <= 100000.0f) || !(dy >= -100000.0f && dy <= 100000.0f))
        return 0;
    out->x.source = sx;
    out->x.destination = dx;
    out->x.scale = scale;
    out->y.source = sy;
    out->y.destination = dy;
    out->y.scale = scale;
    return 1;
}

#endif
