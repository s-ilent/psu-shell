#ifndef PSU_HIGHFPS_CSD_CLOCK_H
#define PSU_HIGHFPS_CSD_CLOCK_H
/* Offline receipt policy only. Caller must prove one native evaluation and
 * one matching clock advance on the same live scene/workspace. Never write
 * the scene clock or invoke the stateful native project/scene update. */
typedef struct
{
    unsigned scene, resource, workspace, frame, generation;
    float evaluated, previous, next, lower, upper, speed, resource_rate, delta;
    unsigned blocked;
} BCSClockReceipt;
static int bcsd_finite(float v)
{
    return v >= -1e30f && v <= 1e30f;
}
static int bcsd_sample(const BCSClockReceipt* r, double phase, float* out)
{
    double step, expected;
    float sample;
    if (!r || !out || !r->scene || !r->resource || !r->workspace || !r->frame || !r->generation || r->blocked ||
        !(phase > 0.0 && phase < 1.0))
        return 0;
    if (!bcsd_finite(r->evaluated) || !bcsd_finite(r->previous) || !bcsd_finite(r->next) || !bcsd_finite(r->lower) ||
        !bcsd_finite(r->upper) || !bcsd_finite(r->speed) || !bcsd_finite(r->resource_rate) || !bcsd_finite(r->delta))
        return 0;
    if (r->previous != r->evaluated || !(r->delta > 0 && r->resource_rate > 0) ||
        !(r->lower < r->evaluated && r->evaluated < r->upper && r->lower < r->next && r->next < r->upper))
        return 0;
    step = (double)r->speed * r->resource_rate * r->delta;
    expected = r->evaluated + step;
    if (!(expected > r->lower && expected < r->upper) || (float)expected != r->next || r->next == r->evaluated)
        return 0;
    sample = (float)(r->evaluated + phase * ((double)r->next - r->evaluated));
    if (r->next > r->evaluated ? !(sample > r->evaluated && sample < r->next)
                               : !(sample < r->evaluated && sample > r->next))
        return 0;
    *out = sample;
    return 1;
}
#endif
