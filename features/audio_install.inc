/* No audio APIs, allocation, or writes during prepare. One shared transaction. */
static int prepare_audio(void)
{
    static const u8 speaker[] = PSU_AUDIO_SPEAKER_CONTEXT_SIG;
    static const struct
    {
        u32 site, length;
        u8 bytes[13];
        u32 hook;
    } sites[] = PSU_AUDIO_GAIN_SITES;
    u32 i, j;
    u8 replacement[13];
    if (audio_speaker_compat)
    {
        if (!match(PSU_AUDIO_SPEAKER_CONTEXT, speaker, COUNT(speaker)) ||
            !check_call(PSU_AUDIO_SPEAKER_CALL, PSU_AUDIO_SPEAKER_ORIGINAL))
            return -1;
        if (!patch_call(PSU_AUDIO_SPEAKER_CALL, (u32)hook_audio_speakers))
            return -1;
    }
    if (audio_effects_volume == 100)
        return 1;
    for (i = 0; i < COUNT(sites); i++)
        if (!match(sites[i].site, sites[i].bytes, sites[i].length))
            return -1;
    for (i = 0; i < COUNT(sites); i++)
    {
        replacement[0] = 0xe8;
        encode_u32(replacement + 1, sites[i].hook - sites[i].site - 5);
        for (j = 5; j < sites[i].length; j++)
            replacement[j] = 0x90;
        if (!stage_patch(sites[i].site, replacement, sites[i].length))
            return -1;
    }
    return 1;
}
