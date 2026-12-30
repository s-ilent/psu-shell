/* Retained geometry mirrors stream 0 only. D3DVERTEXELEMENT9 occupies two
 * DWORDs: Stream/Offset, then Type/Method/Usage/UsageIndex. */
static int rp_batch_decl(const u32* e, u32 n, u32 frequency)
{
    if (frequency != 1 || n < 2 || n > 65 || !e)
        return 0;
    if (e[(n - 1) * 2] != 0xffu || e[(n - 1) * 2 + 1] != 0x11u)
        return 0;
    for (u32 i = 0; i < n - 1; i++)
        if ((e[i * 2] & 0xffffu) || (e[i * 2 + 1] & 0xff00u) || (e[i * 2 + 1] & 255u) >= 17u)
            return 0;
    return 1;
}
/* Only these existing geometry entries derive coverage entirely from vertices. */
static int rp_batch_alpha_safe(u32 kind, u32 alpha)
{
    if (kind >= RP_KIND_COUNT)
        return 0;
    return !alpha || kind == RP_WORLD_COLOUR || kind == RP_WORLD_FIXED_COLOUR || kind == RP_NATIVE_N ||
           kind == RP_BAKED_C1T0 || kind == RP_BAKED_C2T0;
}

/* These geometry entries already reproduce the native alpha expression.
 * A nonzero mask requires every contributing diffuse texture to have
 * retained asset provenance and the existing mutation barrier. Lit and
 * character combiners remain immediate unless explicitly admitted by the
 * forward material contract. */
static u32 rp_batch_alpha_texture_mask(u32 kind)
{
    if (kind >= RP_KIND_COUNT || (!rp_world_colour(kind) && !rp_native_material(kind)))
        return 0;
    u32 count = rp_diffuse_textures(kind);
    return count && count <= 3 ? (1u << count) - 1u : 0;
}
