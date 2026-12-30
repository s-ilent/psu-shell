/* New claims belong to graphics, not to the shared lifecycle owner. */
static int prepare_scene_precision(void)
{
    static const u8 create[] = PSU_SCENE_CREATE_SIG, setup[] = PSU_SCENE_CREATE_SETUP_SIG,
                    args[] = PSU_SCENE_CREATE_ARGS_SIG, bind[] = PSU_SCENE_BIND_SIG, ba[] = PSU_SCENE_BIND_ARGS_SIG,
                    exit[] = PSU_SCENE_EXIT_SIG, ea[] = PSU_SCENE_EXIT_ARGS_SIG, full[] = PSU_SCENE_FULL_CALL_SIG,
                    half[] = PSU_SCENE_HALF_ARGS_SIG, loop[] = PSU_SCENE_LOOP_END_SIG, init[] = PSU_SCENE_INIT_ARGS_SIG,
                    state[] = PSU_SCENE_INIT_STATE_SIG, cont[] = PSU_SCENE_INIT_CONTINUE_SIG;
    if (!match(PSU_SCENE_FULL_CALL_SITE, full, COUNT(full)) || !match(PSU_SCENE_HALF_ARGS_SITE, half, COUNT(half)) ||
        !match(PSU_SCENE_LOOP_END_SITE, loop, COUNT(loop)) || !match(PSU_SCENE_INIT_ARGS_SITE, init, COUNT(init)) ||
        !match(PSU_SCENE_INIT_STATE_SITE, state, COUNT(state)) ||
        !match(PSU_SCENE_INIT_CONTINUE_SITE, cont, COUNT(cont)) ||
        !match(PSU_SCENE_CREATE_SETUP_SITE, setup, COUNT(setup)) ||
        !match(PSU_SCENE_CREATE_ARGS_SITE, args, COUNT(args)) || !match(PSU_SCENE_BIND_ARGS_SITE, ba, COUNT(ba)) ||
        !match(PSU_SCENE_EXIT_ARGS_SITE, ea, COUNT(ea)))
        return -1;
    return stage_render_call(PSU_SCENE_CREATE_SITE, create, COUNT(create), 0, (u32)hook_scene_precision_create) &&
                   stage_render_call(PSU_SCENE_BIND_SITE, bind, COUNT(bind), 0, (u32)hook_scene_precision_bind) &&
                   stage_render_call(PSU_SCENE_EXIT_SITE, exit, COUNT(exit), 0, (u32)hook_scene_precision_exit)
               ? 1
               : -1;
}
