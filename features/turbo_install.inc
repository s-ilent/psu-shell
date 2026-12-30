/* Single ownership of the native pacing call, with a stronger signature of
   the interval/counter data flow when timing observation is enabled. */
static int prepare_turbo(void)
{
    static const u8 sig[] = PSU_TURBO_PACER_SIG;
    static const u8 init[] = PSU_TIMING_INIT_SIG, read_interval[] = PSU_TIMING_READ_INTERVAL_SIG,
                    read_counter[] = PSU_TIMING_READ_COUNTER_SIG, update[] = PSU_TIMING_UPDATE_SIG,
                    write_interval[] = PSU_TIMING_INTERVAL_WRITE_SIG, rate[] = PSU_TIMING_RATE_SIG,
                    dispatch[] = PSU_TIMING_DISPATCH_SIG;
    if (!check_call(PSU_TURBO_SITE, PSU_TURBO_PACER) || !match(PSU_TURBO_PACER, sig, COUNT(sig)) ||
        !match(PSU_TIMING_INIT_SITE, init, COUNT(init)) ||
        !match(PSU_TIMING_READ_INTERVAL_SITE, read_interval, COUNT(read_interval)) ||
        !match(PSU_TIMING_READ_COUNTER_SITE, read_counter, COUNT(read_counter)) ||
        !match(PSU_TIMING_UPDATE_SITE, update, COUNT(update)) ||
        !match(PSU_TIMING_INTERVAL_WRITE_SITE, write_interval, COUNT(write_interval)) ||
        !match(PSU_TIMING_RATE_SITE, rate, COUNT(rate)) || !match(PSU_TIMING_DISPATCH_SITE, dispatch, COUNT(dispatch)))
        return -1;
    return patch_call(PSU_TURBO_SITE, (u32)hook_turbo_pacer) ? 1 : -1;
}
