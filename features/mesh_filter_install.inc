/* Complete argument/virtual-call spans from the native indexed mesh paths. */
static int prepare_mesh_filter(void)
{
    static const u8 a[] = PSU_MESH_INDEXED_A_SIG, b[] = PSU_MESH_INDEXED_B_SIG;
    if (!match(PSU_MESH_INDEXED_A_SITE - 12, a, COUNT(a)) || !match(PSU_MESH_INDEXED_B_SITE - 12, b, COUNT(b)))
        return -1;
    return stage_render_call(PSU_MESH_INDEXED_A_SITE, a + 12, 6, 0, (u32)hook_mesh_indexed) &&
                   stage_render_call(PSU_MESH_INDEXED_B_SITE, b + 12, 6, 0, (u32)hook_mesh_indexed)
               ? 1
               : -1;
}
