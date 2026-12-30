#ifndef PSU_GRAPHICS_PATH_H
#define PSU_GRAPHICS_PATH_H

/* Join without truncating. An overflow leaves the destination untouched.
   The first fragment may be the destination (append in place). */
static int gp_path_join(char* dst, u32 capacity, const char* first, const char* second)
{
    u32 a = 0, b = 0;
    while (a < capacity && first[a])
        ++a;
    if (a == capacity)
        return 0;
    while (b < capacity - a && second[b])
        ++b;
    if (b == capacity - a)
        return 0;
    for (u32 i = 0; i < a; ++i)
        ((volatile char*)dst)[i] = first[i];
    for (u32 i = 0; i < b; ++i)
        ((volatile char*)dst)[a + i] = second[i];
    dst[a + b] = 0;
    return 1;
}

#endif
