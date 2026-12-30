/* Preserve the whole dependency using the shared planner's span limit. */
static int b_match_dependency(u32 addr, const u8* sig, u32 n)
{
    u32 chunk, limit = plan_span_limit();
    if (!image_range(addr, n))
    {
        plan_note_failure(addr);
        return 0;
    }
    while (n)
    {
        chunk = n > limit ? limit : n;
        if (!match(addr, sig, chunk))
            return 0;
        addr += chunk;
        sig += chunk;
        n -= chunk;
    }
    return 1;
}
