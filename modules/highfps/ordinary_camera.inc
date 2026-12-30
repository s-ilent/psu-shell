/* Included after the bounded memory adapter. Native view/projection entry
   hooks close this lease before competing ownership is established. */
static int b_camera_storage(const BCameraScope* s)
{
    return s->index < 10u && B_U32(PSU_B_ROOT) == s->root && B_U32(PSU_B_CAMERA_TABLE + 4u * s->index) == s->entry &&
           b_pose_readable(s->entry, 8) && B_U32(s->entry + 4) == s->camera && b_pose_access(s->camera, 0x134u, 1);
}
static int b_camera_refresh_ready(const BCameraScope* s)
{
    u32 dirty = B_U32(PSU_B_CAM_DIRTY_PTR);
    return render_generation == s->generation && render_ready && b_device_ok() && (u32)render_device == s->device &&
           B_U32(PSU_B_CAM_LIGHT_DEVICE) == s->device &&
           (!dirty || (dirty <= 0xffffffffu - 0x42u && b_pose_access(dirty + 0x42u, 1, 1)));
}
static int b_camera_refresh(const BCameraScope* s)
{
    u32 dirty;
    if (!b_camera_refresh_ready(s))
        return 0;
    b_restoring = 1;
    B_NATIVE(PSU_B_CAM_LIGHT_REFRESH);
    b_restoring = 0;
    if (!b_camera_refresh_ready(s))
        return 0;
    dirty = B_U32(PSU_B_CAM_DIRTY_PTR);
    if (dirty)
        B_U8(dirty + 0x42u) = 1;
    return 1;
}
static void b_ordinary_camera_end(int interrupted)
{
    BCameraScope* s = &b_cam_scope;
    int ok, global_owned;
    u32 c = s->camera;
    if (!s->active)
        return;
    global_owned = bcs_equal((const float*)PSU_B_VIEW_GLOBAL, s->pose, 16);
    if (!b_camera_storage(s))
    {
        s->active = 0;
        ok = 0;
    }
    else
        ok = bcs_restore(s, (float*)(c + 0x10), (float*)(c + 0x50), (float*)(c + 0xd0));
    /* Do not replace another owner's global view. Remove our own view even
       if a device reset prevents restoring the dependent light state. */
    if (global_owned)
    {
        bcs_store((float*)PSU_B_VIEW_GLOBAL, s->old, 16);
        if (!b_camera_refresh(s) || !bcs_equal((const float*)PSU_B_VIEW_GLOBAL, s->old, 16))
            ok = 0;
    }
    else
        ok = 0;
    if (!ok)
        b_fail("ordinary camera restore");
    else if (interrupted)
        ++b_ord_camera_interrupted;
    else
        ++b_ord_camera_ok;
}
static void b_ordinary_camera_group(u32 group)
{
    BCameraScope* s = &b_cam_scope;
    u32 index, entry, c;
    double phase;
    if (b_active)
        return;
    if (s->active)
    {
        c = s->camera;
        if (!b_camera_storage(s) || !b_camera_refresh_ready(s) || B_U32(PSU_B_CAMERA_INDEX) != s->index ||
            !(b_visual_phase() > 0) ||
            !bcs_owned(s, (const float*)(c + 0x10), (const float*)(c + 0x50), (const float*)(c + 0xd0)) ||
            !bcs_equal((const float*)PSU_B_VIEW_GLOBAL, s->pose, 16) ||
            !bcs_equal((const float*)PSU_B_CAM_PROJ_GLOBAL, s->projection, 16) ||
            !bcs_equal((const float*)(c + 0x90), s->projection, 16) || B_U32(PSU_B_CAM_PROJ_MODE))
            b_ordinary_camera_end(1);
        return;
    }
    /* Group 4 is unconditional, after native group 2/shadow composite. */
    if (group != 4u || b_camera_attempted || !b_config_camera || !((phase = b_visual_phase()) > 0 && phase < 1))
        return;
    b_camera_attempted = 1;
    index = B_U32(PSU_B_CAMERA_INDEX);
    if (index >= 10u)
        goto reject;
    entry = B_U32(PSU_B_CAMERA_TABLE + index * 4u);
    if (!b_pose_readable(entry, 8))
        goto reject;
    c = B_U32(entry + 4);
    if (!b_pose_access(c, 0x134u, 1) || c != b_camera || B_U32(c + 0x130u) || B_U32(PSU_B_CAM_PROJ_MODE))
        goto reject;
    if (b_prev.count != 1 || b_curr.count != 1 || b_prev.camera != c || b_curr.camera != c || b_prev.root != b_root ||
        b_curr.root != b_root || b_curr.tick - b_prev.tick != 1u || b_curr.frame - b_prev.frame != 1u ||
        b_curr.tick != b_tick || !bcs_equal(b_curr.projection, b_prev.projection, 16) ||
        !bcs_equal((const float*)(c + 0x90), b_curr.projection, 16) ||
        !bcs_equal((const float*)(c + 0x10), b_curr.view, 16))
        goto reject;
    s->index = index;
    s->entry = entry;
    s->camera = c;
    s->root = b_root;
    s->generation = b_generation;
    s->device = (u32)render_device;
    if (!b_camera_refresh_ready(s) ||
        !bcs_prepare(s, b_prev.view, (const float*)(c + 0x10), (const float*)(c + 0x50), (const float*)(c + 0xd0),
                     (const float*)(c + 0x90), (const float*)PSU_B_VIEW_GLOBAL, (const float*)PSU_B_CAM_PROJ_GLOBAL,
                     phase))
        goto reject;
    bcs_install(s, (float*)(c + 0x10), (float*)(c + 0x50), (float*)(c + 0xd0));
    bcs_store((float*)PSU_B_VIEW_GLOBAL, s->pose, 16);
    if (!b_camera_refresh(s) || !bcs_equal((const float*)PSU_B_VIEW_GLOBAL, s->pose, 16))
    {
        b_ordinary_camera_end(1);
        b_fail("ordinary camera install");
    }
    return;
reject:
    ++b_ord_camera_reject;
}
