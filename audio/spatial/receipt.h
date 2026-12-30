#ifndef PSU_SPATIAL_RECEIPT_H
#define PSU_SPATIAL_RECEIPT_H
#include "projection.h"
#include <stdint.h>
/* Synchronous adapter input; shared persistence copies values immediately. */
typedef struct
{
    uintptr_t owner, record;
    const psu_spatial_vec* source;
    float factor;
    uint32_t kind, request;
} SpatialReceipt;
/* A classified but malformed source is not an authorization to alter a
 * native descriptor. Call only with a synchronously recovered source. */
static inline int spatial_receipt_valid(const SpatialReceipt* r)
{
    return r && r->source && (r->kind == 2 || r->kind == 4) && psu_spatial_finite(r->factor) && r->factor >= 0.f &&
           psu_spatial_finite(r->source->x) && psu_spatial_finite(r->source->y) && psu_spatial_finite(r->source->z);
}
#endif
