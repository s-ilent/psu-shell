/* Same admission boundary as spatial positioning; no independent audio owner. */
static int prepare_selected_audio_diagnostics(PsuExecutable profile)
{
    switch (profile)
    {
    case PSU_EXEC_AOTI_OFFLINE:
        return prepare_audio_diagnostics();
#ifdef PSU_ENABLE_ONLINE_SPATIAL
    case PSU_EXEC_AOTI_ONLINE:
        return prepare_online_audio_diagnostics();
#endif
    default:
        return -1;
    }
}
