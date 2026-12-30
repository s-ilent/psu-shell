#define _GNU_SOURCE
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sys/mman.h>
#include "../audio/spatial/elevation.h"
#include "../profiles/audio_spatial.h"
#include "../profiles/audio_persistence.h"
static char *state, *owner;
static uint32_t mock_vtable = PSU_SPATIAL_VTABLE;
static int mock_fallback = 1;
static unsigned tid = 1, depth, submits, moves, encodes, starts, stops, ticks, enters;
static unsigned recycle_on_enter;
static int32_t submit_result, move_result, start_result;
static psu_spatial_vec last;
static uint32_t last_id;
static int32_t submit(const uint32_t* id, void* d, uint32_t flags)
{
    HOST_CHECK(id && d && flags == 0);
    ++submits;
    return submit_result;
}
static unsigned char encode(char* o, const psu_spatial_vec* s, uint16_t* a, uint16_t* d, float k)
{
    HOST_CHECK(o == owner && !depth);
    ++encodes;
    psu_spatial_vec l = *(psu_spatial_vec*)(o + PSU_SPATIAL_ORIGIN), t = *(psu_spatial_vec*)(o + PSU_PERSIST_LOOK);
    double x = s->x - l.x, y = s->y - l.y, z = s->z - l.z;
    *d = (uint16_t)(sqrt((x * x + y * y + z * z) * k) * 255 / 400);
    double angle = (atan2(z, x) - atan2(t.z - l.z, t.x - l.x) - 3.141592653589793) * 180 / 3.141592653589793;
    *a = (uint16_t)((int)(angle + 720) % 360);
    return 1;
}
static void trig(uint32_t a, float* s, float* c)
{
    HOST_CHECK(!depth);
    double v = (a & 65535) * 6.283185307179586 / 65536;
    *s = sin(v);
    *c = cos(v);
}
static int32_t move(const uint32_t* id, psu_spatial_vec p)
{
    HOST_CHECK(depth == 1 && *id);
    last = p;
    last_id = *id;
    ++moves;
    return move_result;
}
#define PSU_SPATIAL_HOST_TEST 1
#define PSU_SPATIAL_PERSISTENCE_TEST 1
static char* get_state(void)
{
    return state;
}
static char* get_owner(void)
{
    return owner;
}
#define SPATIAL_VTABLE() mock_vtable
#define SPATIAL_HAS_FALLBACK() mock_fallback
#define SPATIAL_STATE() get_state()
#define SPATIAL_OWNER() get_owner()
static unsigned get_thread(void)
{
    return tid;
}
#define SPATIAL_THREAD() get_thread()
static void simulate_timer(void)
{
    if (recycle_on_enter && enters == recycle_on_enter)
    {
        uint32_t generation = 999;
        memcpy(state + PSU_PERSIST_BANK + PSU_PERSIST_GENERATION, &generation, 4);
        recycle_on_enter = 0;
    }
}
#define SPATIAL_ENTER(s) (HOST_CHECK((s) == state), ++enters, simulate_timer(), ++depth)
#define SPATIAL_LEAVE(s) (HOST_CHECK((s) == state && depth), --depth)
#define SPATIAL_SUBMIT_NATIVE(id, d, f) submit(id, d, f)
#define SPATIAL_ENCODE(o, s, a, d, k) encode(o, s, a, d, k)
#define SPATIAL_TRIG(a, s, c) trig(a, s, c)
#define SPATIAL_MOVE(id, p) move(id, p)
#define SPATIAL_START() (++starts, start_result)
#define SPATIAL_STOP() (++stops, 0)
#define SPATIAL_TICK() (++ticks, 0x1234u)
#include "../audio/spatial/elevation_adapter.c"
#define PSU_ONLINE_SPATIAL_HOST_TEST 1
#include "../audio/spatial/online_adapter.inc"
static void word(void* p, int n, uint32_t v)
{
    memcpy((char*)p + n, &v, 4);
}
static char* map(uintptr_t address, size_t n)
{
    char* p = mmap((void*)address, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    HOST_CHECK(p == (void*)address);
    return p;
}
int main(void)
{
    map(0xa6a000, 4096);
    owner = map(0x20000000, 4096);
    state = map(0x21000000, 0x10000);
    word((void*)PSU_SPATIAL_OWNER, 0, (uint32_t)(uintptr_t)owner);
    word(owner, 0, PSU_SPATIAL_VTABLE);
    state[PSU_PERSIST_POSITION_ENABLED] = 1;
    psu_spatial_vec *origin = (psu_spatial_vec*)(owner + PSU_SPATIAL_ORIGIN),
                    *look = (psu_spatial_vec*)(owner + PSU_PERSIST_LOOK);
    char *caller = owner + 0x900, *frame = owner + 0xa00, *r = owner + PSU_PERSIST_RECORDS, *b = spatial_bank(state, 0);
    psu_spatial_vec* source = (psu_spatial_vec*)(r + 0x18);
    uint32_t* id = (uint32_t*)(b + PSU_PERSIST_GENERATION);
    uint32_t desc[16] = {64};
    psu_spatial_vec* pos = (psu_spatial_vec*)(desc + 1);
    word(frame, 0, (uint32_t)(uintptr_t)caller);
    word(frame, 4, 0x76f6ab);
    word(frame, 12, (uint32_t)(uintptr_t)(caller - 0xc));
    word(caller, 0xc, (uint32_t)(uintptr_t)source);
    word(caller, -0x28, (uint32_t)(uintptr_t)owner);
    word(caller, -8, (uint32_t)(uintptr_t)r);
    word(caller, 0x18, 0x3f800000);
    word(r, 0, 2);
    word(r, 8, (uint32_t)(uintptr_t)id);
    *source = (psu_spatial_vec){0, 100, 0};
    *look = (psu_spatial_vec){0, 0, -1};
    b[0] = 4;
    b[1] = 1;
    *id = 7;
    word(b, PSU_PERSIST_3D, 1);
    *pos = (psu_spatial_vec){0, 0, 3.15f};
    /* All five classified native frame routes supply the original distance factor. */
    static const struct
    {
        uint32_t ret;
        int src, polar, owner;
    } routes[] = {
#define ENTRY(a, b, c, d) {a, b, c, d},
        PSU_SPATIAL_ROUTES(ENTRY)
#undef ENTRY
    };
    for (unsigned i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i)
    {
        word(frame, 4, routes[i].ret);
        word(frame, 12, (uint32_t)(uintptr_t)(caller + routes[i].polar));
        word(caller, routes[i].src, (uint32_t)(uintptr_t)source);
        word(caller, routes[i].owner, (uint32_t)(uintptr_t)owner);
        word(caller, (routes[i].ret == 0x76fc3b || routes[i].ret == 0x76fd5a) ? 0x1c : 0x18, 0x40800000);
        *pos = (psu_spatial_vec){0, 0, 6.35f};
        psu_elevation_descriptor(frame, desc);
        HOST_CHECK(pos->x == 0 && fabs(pos->y - 6.375) < .001 && pos->z == 0);
    }
    word(frame, 4, 0x76f6ab);
    word(frame, 12, (uint32_t)(uintptr_t)(caller - 0xc));
    word(caller, 0x18, 0x3f800000);
    *pos = (psu_spatial_vec){0, 0, 3.15f};
    HOST_CHECK(hook_spatial_start() == 0 && starts == 1);
    HOST_CHECK(psu_spatial_submit(frame, id, desc, 0) == 0 && persistent_count == 1 && pos->y > 3 && submits == 1);
    unsigned before = enters;
    for (unsigned i = 0; i < 10000; ++i)
        HOST_CHECK(hook_spatial_tick() == 0x1234);
    HOST_CHECK(!moves && !encodes && !depth && enters - before == 10000);
    origin->y = 50;
    look->y = 50;
    HOST_CHECK(hook_spatial_tick() == 0x1234 && moves == 1 && last_id == 7 && fabs(last.y - 1.59375) < .001);
    origin->y = 150;
    look->y = 150;
    hook_spatial_tick();
    HOST_CHECK(moves == 2 && last.y < 0);
    origin->z = 500;
    look->z = 499;
    hook_spatial_tick();
    HOST_CHECK(moves == 3 && hypot(last.y, last.z) > 12.75);
    *id = 8;
    hook_spatial_tick();
    HOST_CHECK(!persistent_count && moves == 3);
    *pos = (psu_spatial_vec){0, 0, 15};
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count == 1);
    b[0] = 5;
    hook_spatial_tick();
    HOST_CHECK(!persistent_count && moves == 3);
    b[0] = 4;
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count);
    word(frame, 4, 0x76f876);
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(!persistent_count);
    word(frame, 4, 0x76f6ab);
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count);
    source->x = 1;
    hook_spatial_tick();
    HOST_CHECK(!persistent_count);
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count);
    word(r, 0, 0);
    hook_spatial_tick();
    HOST_CHECK(!persistent_count);
    word(r, 0, 2);
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count);
    state[PSU_PERSIST_POSITION_ENABLED] = 0;
    origin->x = 5;
    hook_spatial_tick();
    HOST_CHECK(moves == 3 && persistent_count);
    state[PSU_PERSIST_POSITION_ENABLED] = 1;
    move_result = -5;
    hook_spatial_tick();
    HOST_CHECK(moves == 4 && !persistent_count);
    move_result = 0;
    submit_result = -7;
    HOST_CHECK(psu_spatial_submit(frame, id, desc, 0) == -7 && !persistent_count);
    submit_result = 0;
    tid = 2;
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(!persistent_count);
    tid = 1;
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count);
    HOST_CHECK(hook_spatial_stop() == 0 && stops == 1 && !persistent_count);
    hook_spatial_tick();
    HOST_CHECK(moves == 4);
    start_result = -1;
    HOST_CHECK(hook_spatial_start() == -1);
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(!persistent_count && !depth);
    /* Timer retirement between selection and application must not move the replacement voice. */
    start_result = 0;
    HOST_CHECK(hook_spatial_start() == 0);
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count);
    origin->x += 10;
    before = enters;
    recycle_on_enter = before + 2;
    hook_spatial_tick();
    HOST_CHECK(moves == 4 && !persistent_count && enters - before == 2 && !depth);
    /* Same handle/source but a changed game request or type is not the same emitter. */
    word(caller, 8, 123);
    word(r, 4, 123);
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count);
    word(r, 4, 124);
    hook_spatial_tick();
    HOST_CHECK(!persistent_count && moves == 4);
    word(r, 4, 123);
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count);
    word(r, 0, 4);
    hook_spatial_tick();
    HOST_CHECK(!persistent_count && moves == 4);
    HOST_CHECK(!encodes); /* normal poses never use the native angle/trig fallback */
    /* Degenerate horizontal look direction retains the original native path. */
    word(r, 0, 2);
    *look = *origin;
    psu_spatial_submit(frame, id, desc, 0);
    HOST_CHECK(persistent_count);
    origin->y += 10;
    look->y += 10;
    hook_spatial_tick();
    HOST_CHECK(encodes == 1 && moves == 5);
    /* Bind online owner, then exercise the exact same shared sidecar/lock path. */
    hook_spatial_stop();
    mock_vtable = PSU_ONLINE_SPATIAL_VTABLE;
    mock_fallback = 0;
    word(owner, 0, mock_vtable);
    HOST_CHECK(hook_spatial_start() == 0);
    uint32_t *of = (uint32_t*)frame, *scope = (uint32_t*)caller;
    memset(scope, 0, 96);
    memset(of, 0, 16);
    of[0] = (uint32_t)(uintptr_t)scope;
    of[1] = 0x12345678;
    of[2] = 0x1234;
    of[3] = 0x5678;
    scope[1] = (uint32_t)(uintptr_t)r;
    scope[2] = (uint32_t)(uintptr_t)owner;
    scope[3] = (uint32_t)(uintptr_t)source;
    scope[4] = 0x3f800000;
    scope[5] = 0x753874;
    scope[6] = of[2];
    scope[7] = of[3];
    scope[18] = 456;
    word(r, 0, 0);
    word(r, 4, 0);
    *origin = (psu_spatial_vec){0, 0, 0};
    *look = (psu_spatial_vec){0, 0, -1};
    *source = (psu_spatial_vec){0, 100, 0};
    *pos = (psu_spatial_vec){0, 0, 3.15f};
    SpatialReceipt receipt;
    HOST_CHECK(online_spatial_context(of, desc, (uintptr_t)owner, 0x12345678, &receipt));
    HOST_CHECK(spatial_submit_receipt(&receipt, id, desc, 0) == 0 && persistent_count == 1);
    word(r, 0, 2);
    word(r, 4, 456);
    word(r, 8, (uint32_t)(uintptr_t)id);
    unsigned old_moves = moves, old_encodes = encodes;
    origin->y = 50;
    look->y = 50;
    hook_spatial_tick();
    HOST_CHECK(moves == old_moves + 1 && fabs(last.y - 1.59375) < .001 && encodes == old_encodes);
    *look = *origin;
    origin->y += 5;
    look->y += 5;
    hook_spatial_tick();
    HOST_CHECK(moves == old_moves + 1 && encodes == old_encodes && persistent_count);
    word(r, 4, 457);
    hook_spatial_tick();
    HOST_CHECK(!persistent_count && moves == old_moves + 1);
    hook_spatial_stop();
    HOST_CHECK(!persistent_count && !depth);
    printf("%u native-shaped submissions, %u ticks, %u position updates, generation/reuse/neutral/failure/lifecycle "
           "and unlocked math PASS\n",
           submits, ticks, moves);
}
