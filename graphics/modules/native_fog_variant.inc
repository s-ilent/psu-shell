/* Shared compile variant for programmable scene colour and AO. */
#ifndef PSU_NATIVE_FOG_VARIANT_INC
#define PSU_NATIVE_FOG_VARIANT_INC
static const struct
{
    const char *name, *definition;
} ns_fog_macros[] = {{"PSU_NATIVE_TABLE_FOG", "1"}, {0, 0}};
static const struct
{
    const char *name, *definition;
} ns_pixel_macros[] = {{"PSU_NATIVE_PIXEL_LIGHT", "1"}, {0, 0}},
  ns_pixel_fog_macros[] = {{"PSU_NATIVE_PIXEL_LIGHT", "1"}, {"PSU_NATIVE_TABLE_FOG", "1"}, {0, 0}};
static int ns_pixel_entry(char out[64], const char* entry)
{
    unsigned n = 0;
    while (entry[n])
    {
        if (n >= 58)
            return 0;
        out[n] = entry[n];
        n++;
    }
    out[n++] = 'P'; out[n++] = 'i'; out[n++] = 'x'; out[n++] = 'e'; out[n++] = 'l'; out[n] = 0;
    return 1;
}
static const void* ns_variant_macros(unsigned mode)
{
    return mode == 3 ? (const void*)ns_pixel_fog_macros :
           mode == 2 ? (const void*)ns_pixel_macros :
           mode == 1 ? (const void*)ns_fog_macros : 0;
}
static int ns_fog_entry(char out[64], const char* entry)
{
    unsigned n = 0;
    while (entry[n])
    {
        if (n >= 60)
            return 0;
        out[n] = entry[n];
        n++;
    }
    out[n++] = 'F';
    out[n++] = 'o';
    out[n++] = 'g';
    out[n] = 0;
    return 1;
}
#endif
