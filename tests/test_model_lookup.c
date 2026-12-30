#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
#include "../modules/highfps/camera_predict.h"
#include "../modules/highfps/model_pose.h"
static BModelHistory history[B_MODEL_SLOTS], reference[B_MODEL_SLOTS];
static unsigned decisions, probes, hits, reference_probes;
static u32 rng = 0x9e3779b9u;
_Static_assert(sizeof(BModelHistory) % 16 == 0 && offsetof(BModelHistory, scratch) % 16 == 0, "scratch alignment");
static u32 rnd(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}
static BModelKey key(u32 id)
{
    BModelKey k = {0x700000 + id * 16, 0x100000 + id * 64, 0x800000, 0x542000 + (id % 4) * 5, id % 64, 7, 1 + id % 256};
    return k;
}
static BModelHistory* linear_find(BModelHistory* h, const BModelKey* k, u32 frame, int create)
{
    u32 i;
    BModelHistory* free_slot = 0;
    if (!frame || !k->model || !k->source || !k->root || !k->n || k->n > B_MODEL_BONES)
        return 0;
    for (i = 0; i < B_MODEL_SLOTS; i++)
    {
        ++reference_probes;
        if (h[i].frame && bm_key_equal(&h[i].key, k))
            return h + i;
        if (!free_slot && (!h[i].frame || frame - h[i].frame > 1u))
            free_slot = h + i;
    }
    if (!create || !free_slot)
        return 0;
    free_slot->key = *k;
    free_slot->frame = 0;
    free_slot->prev_valid = 0;
    free_slot->bad = 0;
    return free_slot;
}
/* Inspect hints before the call to count the exact candidate probes, without
   introducing instrumentation into the production helper. */
static unsigned hint_probes(const BModelKey* k)
{
    u32 i, *h = history[bm_hint_bucket(k)].hints;
    for (i = 0; i < 4u; i++)
        if (h[i] && h[i] <= B_MODEL_SLOTS && history[h[i] - 1u].frame && bm_key_equal(&history[h[i] - 1u].key, k))
        {
            ++hits;
            return i + 1u;
        }
    return 4u;
}
static void lookup(BModelKey k, u32 frame, int create, int observe)
{
    unsigned before = reference_probes, oldhits = hits, hp = hint_probes(&k);
    BModelHistory *a = bm_find(history, &k, frame, create), *b = linear_find(reference, &k, frame, create);
    HOST_CHECK((a != 0) == (b != 0));
    if (a)
    {
        HOST_CHECK(a - history == b - reference);
        HOST_CHECK(a->frame == b->frame && a->bad == b->bad && a->prev_valid == b->prev_valid &&
               bm_key_equal(&a->key, &b->key));
        if (observe)
        {
            a->frame = b->frame = frame;
            a->bad = b->bad = (rnd() % 11 == 0);
            a->prev_valid = b->prev_valid = rnd() & 1;
        }
    }
    if (frame && k.model && k.source && k.root && k.n && k.n <= B_MODEL_BONES)
        probes += hp + (hits == oldhits ? reference_probes - before : 0);
    ++decisions;
}
int main(void)
{
    for (u32 i = 0; i < B_MODEL_SLOTS; i++)
        lookup(key(i), 1, 1, 1);
    lookup(key(500), 1, 1, 1);
    lookup(key(500), 2, 1, 1);
    /* Repeated draws with a full, stable table; count the hint fast path. */
    probes = hits = reference_probes = 0;
    for (u32 frame = 2; frame <= 61; frame++)
        for (u32 i = 0; i < B_MODEL_SLOTS; i++)
        {
            lookup(key(i), frame, 1, 1);
            lookup(key(i), frame, 0, 0);
            lookup(key(i), frame, 0, 0);
            lookup(key(i), frame, 0, 0);
        }
    printf("stable model table: %u hint hits; %u vs %u candidate probes\n", hits, probes, reference_probes);
    HOST_CHECK(hits > 28000 && probes < reference_probes / 4);
    /* Explicitly put five identities into one bucket to force eviction. */
    BModelKey coll[5];
    u32 n = 0;
    for (u32 id = 0; n < 5; id++)
        if (bm_hint_bucket(&(BModelKey){0x700000 + id * 16, 0x100000 + id * 64, 0x800000, 0x542000 + (id % 4) * 5,
                                        id % 64, 7, 1 + id % 256}) == 0)
            coll[n++] = key(id);
    bm_clear(history);
    bm_clear(reference);
    for (u32 i = 0; i < 5; i++)
        lookup(coll[i], 62, 1, 1);
    for (u32 i = 0; i < 5; i++)
        lookup(coll[i], 62, 0, 0);
    /* Random churn, expired identity reuse, invalid keys, clear, and wrap. */
    for (u32 round = 0; round < 400; round++)
    {
        u32 frame = round < 300 ? 63 + round : 0xffffffc0u + round - 300u;
        if (round % 17 == 0)
        {
            bm_clear(history);
            bm_clear(reference);
        }
        for (u32 j = 0; j < 300; j++)
        {
            BModelKey k = key(rnd() % 300);
            u32 mode = rnd() % 16;
            if (mode == 0)
                k.n = 0;
            if (mode == 1)
                k.source = 0;
            if (mode == 2)
                k.root = 0;
            if (mode == 3)
                k.n = B_MODEL_BONES + 1;
            lookup(k, frame, mode & 1, mode & 1);
        }
        for (u32 i = 0; i < B_MODEL_SLOTS; i++)
            HOST_CHECK(history[i].frame == reference[i].frame && history[i].bad == reference[i].bad &&
                   history[i].prev_valid == reference[i].prev_valid &&
                   (!history[i].frame || bm_key_equal(&history[i].key, &reference[i].key)));
    }
    /* Live observation semantics still poison a mismatched duplicate. */
    bm_clear(history);
    BModelKey k = key(0);
    float a[16] = {0}, b[16] = {0};
    a[0] = a[5] = a[10] = a[15] = b[0] = b[5] = b[10] = b[15] = 1;
    b[12] = 1;
    HOST_CHECK(bm_observe(history, &k, 1, a) && bm_observe(history, &k, 2, b));
    HOST_CHECK(bm_replay_at(history, &k, 2, b, .5));
    b[12] = 2;
    HOST_CHECK(!bm_observe(history, &k, 2, b));
    b[12] = 1;
    HOST_CHECK(!bm_replay_at(history, &k, 2, b, .5));
    printf("%u exact lookup decisions including saturation, collisions, stale hints, rollover and clears PASS\n",
           decisions);
    return 0;
}
