/* Journal before modifying each page segment, then roll back in reverse order. */
typedef struct
{
    u32 site, length, protection;
    u8 original[32];
} PatchRecord;
static PatchRecord journal[2048];
static u32 journal_count;
static int write_patch(u32 site, const u8* bytes, u32 length)
{
    u32 old, tmp, i;
    PatchRecord* r;
    if (!length || length > 32 || ((site & 4095) + length > 4096) || journal_count == COUNT(journal) ||
        !VirtualProtect((void*)site, length, 0x40, &old))
    {
        failed_address = site;
        return 0;
    }
    r = &journal[journal_count++];
    r->site = site;
    r->length = length;
    r->protection = old;
    for (i = 0; i < length; i++)
        r->original[i] = ((const u8*)site)[i];
    for (i = 0; i < length; i++)
        ((volatile u8*)site)[i] = bytes[i];
    {
        int flushed = FlushInstructionCache(GetCurrentProcess(), (void*)site, length);
        int restored = VirtualProtect((void*)site, length, old, &tmp);
        if (!flushed || !restored)
        {
            failed_address = site;
            return 0;
        }
    }
    return 1;
}
static int rollback_patches(void)
{
    u32 old, tmp, i;
    int ok = 1;
    while (journal_count)
    {
        PatchRecord* r = &journal[--journal_count];
        if (!VirtualProtect((void*)r->site, r->length, 0x40, &old))
        {
            ok = 0;
            continue;
        }
        for (i = 0; i < r->length; i++)
            ((volatile u8*)r->site)[i] = r->original[i];
        if (!FlushInstructionCache(GetCurrentProcess(), (void*)r->site, r->length))
            ok = 0;
        if (!VirtualProtect((void*)r->site, r->length, r->protection, &tmp))
            ok = 0;
    }
    if (!ok)
        OutputDebugStringA("PSU trace: rollback incomplete");
    return ok;
}
