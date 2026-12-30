#ifndef PSU_SCENE_CAMERA_H
#define PSU_SCENE_CAMERA_H
/* Native camera angles are 65536 units per revolution. The parameter block
   is copied, never rewritten, so native zoom/blends and clone inputs remain authored. */
static int scene_projection_adjust(u32* dst, const u32* src, u32 w, u32 h, u32 wide, u32 percent, int aspect)
{
    union
    {
        u32 u;
        float f;
    } a, n, f;
    u32 i, angle, next;
    float corrected;
    if (!src || !dst || percent < 75 || percent > 150 || !w || !h || w > 7680 || h > 4320)
        return 0;
    angle = src[1];
    a.u = src[2];
    n.u = src[3];
    f.u = src[4];
    if (!angle || angle >= 32768 || !(a.f >= .125f && a.f <= 8.0f && n.f > 0 && f.f > n.f && f.f <= 1.0e9f))
        return 0;
    corrected = a.f;
    if (aspect)
        corrected = a.f * ((float)w / (float)h) / (wide ? 16.0f / 9.0f : 4.0f / 3.0f);
    if (!(corrected >= .125f && corrected <= 16.0f))
        return 0;
    next = angle;
    if (percent != 100)
    {
        next = (angle * percent + 50) / 100;
        /* Never cross 180 degrees. Do not reduce an already wider native
           angle when the user requests a boost. */
        if (next > 29127 && next > angle)
            next = angle > 29127 ? angle : 29127;
        if (!next)
            next = 1;
    }
    if (next == angle && corrected == a.f)
        return 0;
    for (i = 0; i < 12; i++)
        dst[i] = src[i];
    dst[1] = next;
    a.f = corrected;
    dst[2] = a.u;
    return 1;
}
/* Use a bounded, positive sqrt for the two [0,1] cone components. No CRT
   dependency; initial IEEE-754 estimate plus Newton refinement. */
static float scene_cone_sqrt(float x)
{
    union
    {
        u32 u;
        float f;
    } t;
    u32 i;
    if (x <= 0)
        return 0;
    t.f = x;
    t.u = (t.u >> 1) + 0x1fc00000u;
    for (i = 0; i < 4; i++)
        t.f = .5f * (t.f + x / t.f);
    return t.f;
}
static int scene_projection_cone(const float* p, float* sine, float* cosine)
{
    float x, y, t, c, s;
    if (!(p[0] > 0.00001f && p[0] < 1.0e6f && p[5] > 0.00001f && p[5] < 1.0e6f))
        return 0;
    x = 1.0f / p[0];
    y = 1.0f / p[5];
    t = x * x + y * y;
    c = scene_cone_sqrt(1.0f / (1.0f + t));
    /* A small conservative margin covers float and native cone-test error. */
    if (c > .00001f)
        c -= .00001f;
    s = scene_cone_sqrt(1.0f - c * c);
    *sine = s;
    *cosine = c;
    return 1;
}
#endif
