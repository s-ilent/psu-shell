typedef unsigned long u32;
typedef unsigned char u8;
#include "../core/controller_actions.h"
#include "../core/controller_profiles.h"
extern void* allocate(u32);
extern void release(void*);
static CaProfiles profiles;
int parse_profiles(const char* data, u32 size, CaConfig* c)
{
    return ca_profiles_parse(data, size, c, &profiles, allocate, release);
}
