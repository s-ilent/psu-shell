#include <stdint.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint32_t u32;
typedef uint8_t u8;
#include "../core/controller_actions.h"
#include "../core/controller_profiles.h"
static unsigned allocations, freed, fail_at;
static void* allocate(u32 n)
{
    if (fail_at && allocations == fail_at)
        return 0;
    allocations++;
    return malloc(n);
}
static void release(void* p)
{
    freed++;
    free(p);
}
static int parse(const char* s, CaConfig* b, CaProfiles* p)
{
    return ca_profiles_parse(s, strlen(s), b, p, allocate, release);
}
#define G "1234567890abcdef1234567890abcdef"
#define S "[Controller." G "]\n"
#define SERIAL "[Controller." G ".serial.4142]\n"
#define LEGACY "[ControllerProfiles]\nProfile1=" G ",1,2,3,4,10,11,27,28,8,9,5,7,12,15,13,14,8,12,25,125,1,1,0,45\n"
int main(void)
{
    CaProfiles p = {0};
    CaConfig base, c;
    CaIdentity id = {0};
    char section[CA_SECTION_MAX];
    ca_defaults_init(&base);
    const char* model = "Controller." G;
    HOST_CHECK(ca_section_parse(model, model + 43, &id) == 1);
    ca_section_format(&id, section);
    HOST_CHECK(!strcmp(section, "Controller." G));
    HOST_CHECK(parse(SERIAL "RumbleStrength=15\n" S "MoveDeadZone=8\nName=DualSense\nConfirm=1\nCancel=2\n", &base, &p));
    ca_profile_resolve(&p, &id, &base, &c);
    HOST_CHECK(c.move_dead == 8 && c.binding[1] == 1 && c.rumble_strength == 100);
    ca_identity_serial(&id, "AB");
    ca_profile_resolve(&p, &id, &base, &c);
    HOST_CHECK(c.move_dead == 8 && c.rumble_strength == 15);
    base.camera_dead = 9;
    ca_profile_resolve(&p, &id, &base, &c);
    HOST_CHECK(c.camera_dead == 9);
    ca_section_format(&id, section);
    HOST_CHECK(!strcmp(section, "Controller." G ".serial.4142"));
    const char* bad[] = {S S,
                         S "Confirm=1\n",
                         S "RumbleStrength=101\n",
                         S "Attack=257\n",
                         S "Attack=1\nattack=2\n",
                         S "Name=x\nname=y\n",
                         S "Name=\xed\xa0\x80\n",
                         S LEGACY,
                         "[Controller.00000000000000000000000000000000]\n",
                         "[Controller." G ".serial.00]\n",
                         "[Controller." G ".serial.4]\n"};
    for (unsigned i = 0; i < sizeof(bad) / sizeof(*bad); i++)
    {
        HOST_CHECK(!parse(bad[i], &base, &p));
        ca_profile_resolve(&p, &id, &base, &c);
        HOST_CHECK(c.rumble_strength == 15);
    }
    HOST_CHECK(parse(LEGACY, &base, &p));
    ca_profile_resolve(&p, &id, &base, &c);
    HOST_CHECK(c.rumble_strength == 45 && c.move_dead == 8 && c.camera_dead == 12 && p.first->legacy);
    char big[16384];
    size_t len = 0;
    for (unsigned i = 1; i <= 128; i++)
        len += sprintf(big + len, "[Controller.%032x]\nRumbleStrength=%u\n", i, i % 101);
    HOST_CHECK(parse(big, &base, &p));
    unsigned count = 0;
    for (CaProfile* q = p.first; q; q = q->next)
        count++;
    HOST_CHECK(count == 128);
    fail_at = allocations + 2;
    HOST_CHECK(!parse(big, &base, &p));
    count = 0;
    for (CaProfile* q = p.first; q; q = q->next)
        count++;
    HOST_CHECK(count == 128);
    fail_at = 0;
    ca_profiles_free(&p, release);
    HOST_CHECK(allocations == freed);
    puts("128 identity profiles, inheritance/order, serial override, migration, duplicate/range rejection and "
         "allocation rollback PASS");
}
