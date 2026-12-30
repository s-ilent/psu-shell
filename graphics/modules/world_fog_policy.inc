/* D3D9 table fog for the known symmetric perspective world path.
 * Keep the fog term separate from the occluded material contribution.
 * No vertex fog approximation: unsupported modes keep native fallback. */
static int wf_constants(float out[12], unsigned enabled, unsigned table, unsigned colour, float start, float end,
                        float density, const float* projection, unsigned w_fog)
{
    for (unsigned i = 0; i < 12; i++)
        out[i] = 0;
    if (!enabled)
        return 1;
    if (table < 1 || table > 3 || !projection)
        return 0;
    if (!(projection[10] >= -1e20f && projection[10] <= 1e20f && projection[14] >= -1e20f && projection[14] <= 1e20f &&
          (projection[11] == 1 || projection[11] == -1)))
        return 0;
    if (table == 3)
    {
        if (!(start >= -1e20f && end <= 1e20f && end > start))
            return 0;
        out[0] = start;
        out[1] = end;
    }
    else
    {
        if (!(density >= 0 && density <= 1e20f))
            return 0;
        out[2] = density;
    }
    out[3] = (float)table;
    out[4] = (float)((colour >> 16) & 255) / 255;
    out[5] = (float)((colour >> 8) & 255) / 255;
    out[6] = (float)(colour & 255) / 255;
    out[8] = projection[10];
    out[9] = projection[14];
    out[10] = projection[11];
    out[11] = (float)(w_fog != 0);
    return 1;
}
