#ifndef PSU_TRACE_SAMPLES_H
#define PSU_TRACE_SAMPLES_H
/* Zero-initialized, bounded open-addressed diagnostic table. The first word
   of each slot is its sample count (zero = empty); exact keys follow it.
   Preserve insertion caps and per-key limits without scanning all producers.
   Single-threaded callers have the same ownership as the old trace tables. */
static unsigned trace_key_hash(const unsigned* key, unsigned words)
{
    unsigned i, h = 0x9e3779b9u;
    for (i = 0; i < words; i++)
    {
        h ^= key[i] + 0x9e3779b9u + (h << 6) + (h >> 2);
    }
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    return h ^ (h >> 16);
}
static int trace_sample_take(unsigned* table, unsigned slots, unsigned words, const unsigned* key, unsigned cap,
                             unsigned* used, unsigned limit)
{
    unsigned i, j, index, *p;
    if (!slots || (slots & (slots - 1)) || !words || words > 5 || cap > slots / 2 || !limit)
        return 0;
    index = trace_key_hash(key, words) & (slots - 1);
    for (i = 0; i < slots; i++, index = (index + 1) & (slots - 1))
    {
        p = table + index * (words + 1);
        if (!p[0])
        {
            if (*used >= cap)
                return 0;
            for (j = 0; j < words; j++)
                p[j + 1] = key[j];
            p[0] = 1;
            ++*used;
            return 1;
        }
        for (j = 0; j < words; j++)
            if (p[j + 1] != key[j])
                break;
        if (j == words)
        {
            if (p[0] >= limit)
                return 0;
            ++p[0];
            return 1;
        }
    }
    return 0;
}
#endif
