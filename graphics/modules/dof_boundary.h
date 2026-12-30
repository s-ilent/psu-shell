#ifndef PSU_DOF_BOUNDARY_H
#define PSU_DOF_BOUNDARY_H
/* One ordinary scene. Bucket 39 is native DoF; the first subsequent
 * ordered callback is the last opportunity before later post/UI work. */
typedef struct {
    unsigned native_drawn, post_seen;
} DofBoundary;
static inline void dof_boundary_reset(DofBoundary* b)
{
    b->native_drawn = b->post_seen = 0;
}
static inline void dof_boundary_leave(DofBoundary* b, unsigned category, unsigned replaced,
                               unsigned draws_before, unsigned draws_after)
{
    /* Conservative: any native draw in the DoF bucket prevents fallback. */
    if (category == 39 && !replaced && draws_before != draws_after)
        b->native_drawn = 1;
}
static inline int dof_boundary_post(DofBoundary* b, unsigned category, unsigned native_category,
                             unsigned mode, unsigned committed, unsigned fault)
{
    if (!mode || category < 40 || category > 59 || b->post_seen)
        return 0;
    if (category != native_category) {
        if (category >= 57) b->post_seen = 1; /* UI may already be drawing. */
        return 0;
    }
    /* Do not retry at a later callback: fog or other post work may have drawn. */
    b->post_seen = 1;
    return !committed && !fault && !b->native_drawn;
}
#endif
