/* Local-pose probe: 48-byte NN records, words 3 and 11 are padding. */
#define B_NATIVE_BONES 256u
static int bn_field(u32 i)
{
    return i % 12u != 3u && i % 12u != 11u;
}
static int bn_finite(u32 bits)
{
    return (bits & 0x7f800000u) != 0x7f800000u;
}
static int bn_time(float time, float start, float end, float* next)
{
    /* Interior only; don't cross clip boundaries or test wraps in this probe. */
    if (!(time >= start && time < end && end - start > 0.f))
        return 0;
    *next = time + .25f;
    return *next > time && *next < end;
}
static int bn_track_safe(u32 flags)
{
    return !(flags & 0xc0000u);
}
static int bn_diff(const u32* a, const u32* b, u32 n, u32* changed)
{
    u32 i;
    *changed = 0;
    if (!n || n > B_NATIVE_BONES)
        return 0;
    for (i = 0; i < n * 12u; i++)
        if (bn_field(i))
        {
            if (!bn_finite(a[i]) || !bn_finite(b[i]))
                return 0;
            if (a[i] != b[i] && ((a[i] | b[i]) & 0x7fffffffu))
                ++*changed;
        }
    return 1;
}

/* Exclude special/IK branches and non-topological parent references. */
static int bn_node_safe(u32 flags, int parent, u32 index)
{
    return !(flags & 0x1e000u) && (parent == -1 || (parent >= 0 && (u32)parent < index));
}
static int bn_matrix_diff(const u32* a, const u32* b, u32 n, u32* changed)
{
    u32 i;
    *changed = 0;
    if (!n || n > B_NATIVE_BONES)
        return 0;
    for (i = 0; i < n * 16u; i++)
    {
        if (!bn_finite(a[i]) || !bn_finite(b[i]))
            return 0;
        if (a[i] != b[i] && ((a[i] | b[i]) & 0x7fffffffu))
            ++*changed;
    }
    return 1;
}

/* Preserve postprocessed translation, quaternion and scale as atomic groups.
   Padding comes from the actual hierarchy input, never from the sampler. */
static int bn_merge(const u32* base, const u32* next, const u32* actual, u32* merged, u32 n, u32* preserved,
                    u32* replaced, u32* diff)
{
    u32 i, j, k, off, len, modified, delta;
    *preserved = *replaced = *diff = 0;
    if (!n || n > B_NATIVE_BONES)
        return 0;
    for (i = 0; i < n; i++)
    {
        for (j = 0; j < 12; j++)
            merged[i * 12 + j] = actual[i * 12 + j];
        for (j = 0; j < 3; j++)
        {
            off = i * 12 + j * 4;
            len = j == 1 ? 4 : 3;
            modified = delta = 0;
            for (k = 0; k < len; k++)
            {
                u32 a = base[off + k], b = actual[off + k], c = next[off + k];
                if (!bn_finite(a) || !bn_finite(b) || !bn_finite(c))
                    return 0;
                if (a != b && ((a | b) & 0x7fffffffu))
                {
                    modified = 1;
                    ++*diff;
                }
                if (a != c && ((a | c) & 0x7fffffffu))
                    delta = 1;
            }
            if (modified)
            {
                ++*preserved;
                continue;
            }
            if (delta)
            {
                ++*replaced;
                for (k = 0; k < len; k++)
                    merged[off + k] = next[off + k];
            }
        }
    }
    return 1;
}

/* Parity checks need a boolean, not the complete changed-word count.
   Equal nonfinite values still reject; signed zeros remain equivalent. */
static int bn_same_word(u32 a, u32 b)
{
    return bn_finite(a) && (a == b || !((a | b) & 0x7fffffffu));
}
static int bn_same_local(const u32* a, const u32* b, u32 n)
{
    u32 i, j;
    if (!n || n > B_NATIVE_BONES)
        return 0;
    for (i = 0; i < n; i++, a += 12, b += 12)
        for (j = 0; j < 12; j++)
            if (j != 3 && j != 11 && !bn_same_word(a[j], b[j]))
                return 0;
    return 1;
}
static int bn_same_matrix(const u32* a, const u32* b, u32 n)
{
    u32 i;
    if (!n || n > B_NATIVE_BONES)
        return 0;
    for (i = 0; i < n * 16u; i++)
        if (!bn_same_word(a[i], b[i]))
            return 0;
    return 1;
}
