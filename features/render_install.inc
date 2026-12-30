/* Replace complete instruction spans. For short virtual CALLs, replace the
   preceding global loads and PUSH too: PUSH [absolute global]; CALL rel32;
   NOP padding. COM stdcall callee pops exactly the original argument list. */
static int stage_render_call(u32 site, const u8* sig, u32 n, u32 global, u32 target)
{
    u8 bytes[32];
    u32 i, offset = 0;
    if (n > COUNT(bytes) || n < (global ? 11u : 5u) || !match(site, sig, n))
        return 0;
    for (i = 0; i < n; i++)
        ((volatile u8*)bytes)[i] = 0x90;
    if (global)
    {
        bytes[0] = 0xff;
        bytes[1] = 0x35;
        encode_u32(bytes + 2, global);
        offset = 6;
    }
    bytes[offset] = 0xe8;
    encode_u32(bytes + offset + 1, target - site - offset - 5);
    return stage_patch(site, bytes, n);
}
static int prepare_render(void)
{
    static const u8 create[] = PSU_RENDER_CREATE_SIG, begin[] = PSU_RENDER_BEGIN_SIG, end[] = PSU_RENDER_END_SIG,
                    present[] = PSU_RENDER_PRESENT_SIG, reset[] = PSU_RENDER_RESET_SIG,
                    release[] = PSU_RENDER_RELEASE_SIG;
    static const u8 ca[] = PSU_RENDER_CREATE_ARGS_SIG, ba[] = PSU_RENDER_BEGIN_ARGS_SIG, ea[] = PSU_RENDER_END_ARGS_SIG,
                    pa[] = PSU_RENDER_PRESENT_ARGS_SIG, ra[] = PSU_RENDER_RESET_ARGS_SIG,
                    rg[] = PSU_RENDER_RELEASE_GUARD_SIG;
    if (!match(PSU_RENDER_CREATE_ARGS_SITE, ca, COUNT(ca)) || !match(PSU_RENDER_BEGIN_ARGS_SITE, ba, COUNT(ba)) ||
        !match(PSU_RENDER_END_ARGS_SITE, ea, COUNT(ea)) || !match(PSU_RENDER_PRESENT_ARGS_SITE, pa, COUNT(pa)) ||
        !match(PSU_RENDER_RESET_ARGS_SITE, ra, COUNT(ra)) || !match(PSU_RENDER_RELEASE_GUARD_SITE, rg, COUNT(rg)))
        return -1;
    return stage_render_call(PSU_RENDER_CREATE_SITE, create, COUNT(create), PSU_RENDER_FACTORY_PTR,
                             (u32)hook_render_create) &&
                   stage_render_call(PSU_RENDER_BEGIN_SITE, begin, COUNT(begin), 0, (u32)hook_render_begin) &&
                   stage_render_call(PSU_RENDER_END_SITE, end, COUNT(end), 0, (u32)hook_render_end) &&
                   stage_render_call(PSU_RENDER_PRESENT_SITE, present, COUNT(present), PSU_RENDER_DEVICE_PTR,
                                     (u32)hook_render_present) &&
                   stage_render_call(PSU_RENDER_RESET_SITE, reset, COUNT(reset), PSU_RENDER_DEVICE_PTR,
                                     (u32)hook_render_reset) &&
                   stage_render_call(PSU_RENDER_RELEASE_SITE, release, COUNT(release), PSU_RENDER_DEVICE_PTR,
                                     (u32)hook_render_release)
               ? 1
               : -1;
}
