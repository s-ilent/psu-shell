/* Sole public factory forwarding boundary. Future input feature wraps the
   successful factory result here, never by exporting a competing proxy. */
long WIN ProxyDirectInput8Create(HANDLE instance, u32 version, const void* iid, void** out, void* outer)
{
    DI_CREATE real;
    /* The legacy UI banner names the compiled offline address map. */
    if (active_executable != PSU_EXEC_PSUC || status != 1)
        announce();
    announce_features();
    real = system_dinput_factory();
    if (!real)
        return (long)0x80004005;
    return real(instance, version, iid, out, outer);
}
BOOL WIN DllMain(HANDLE dll, u32 reason, void* reserved)
{
    (void)reserved;
    if (reason != 1)
        return 1;
    log_session_open(dll);
#ifndef PSU_WITH_IMGUI
    DisableThreadLibraryCalls(dll);
#endif
    read_config(dll);
    controller_bind(dll, &ca_config, &ca_profiles, input_has_focus, mc_start_report);
#ifdef PSU_WITH_IMGUI
    status = config_state < 0 ? -1 : install_runtime(config_effective_features, 1);
#else
    status = config_state < 0 ? -1 : install_runtime(config_effective_features, 0);
#endif
    if(config_state<0){plan_reset();plan_set_error(PLAN_CONFIG_INVALID);announce_install_error(plan_diagnostic(),0,0);}
    /* A rejected or rolled-back plan must not advertise active consumers. */
    if (status != 1)
        enabled_features = 0;
    if (status == 1)
    {
        if (feature_enabled(FEATURE_RENDER))
            render_subscribe(render_log_event, 0);
        if (feature_enabled(FEATURE_GRAPHICS))
            gp_register(dll);
        if (feature_enabled(FEATURE_TIMING))
            timing_subscribe(timing_log_event, 0);
        if (feature_enabled(FEATURE_INPUT))
            input_subscribe(input_log_event, 0);
        if (feature_enabled(FEATURE_HIGHFPS))
            highfps_register();
#ifdef PSU_WITH_IMGUI
        if (feature_enabled(FEATURE_DEBUG))
            debug_register();
#endif
    }
    return 1;
}
