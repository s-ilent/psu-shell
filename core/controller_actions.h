/* Pure AOTI joystick action policy. Physical source IDs: 0=none, SDL
   button enum + 1 (1..26), 27/28=left/right trigger. */
#define CA_ACTIONS 16
#define CA_SOURCES 28
static const u32 ca_masks[CA_ACTIONS] = {1,    2,    4,  8,   16,          32,          256,         512,
                                         1024, 2048, 64, 128, 0x10000000u, 0x80000000u, 0x20000000u, 0x40000000u};
static const u8 ca_defaults[CA_ACTIONS] = {1, 2, 3, 4, 10, 11, 27, 28, 8, 9, 5, 7, 12, 15, 13, 14};
typedef struct CaConfig
{
    u8 binding[CA_ACTIONS];
    u32 move_dead, camera_dead, trigger, sensitivity, invert_y, radial_move, radial_camera, rumble_strength;
} CaConfig;
typedef struct
{
    u32 held, not_held, pressed, released;
    float move_x, move_y, camera_x, camera_y;
    u32 flags;
} CaState;
typedef char CaStateSize[sizeof(CaState) == 36 ? 1 : -1];
static void ca_defaults_init(CaConfig* c)
{
    u32 i;
    for (i = 0; i < CA_ACTIONS; i++)
        c->binding[i] = ca_defaults[i];
    c->move_dead = c->camera_dead = 25;
    c->trigger = 25;
    c->sensitivity = 100;
    c->invert_y = c->radial_move = c->radial_camera = 0;
    c->rumble_strength = 100;
}
static int ca_valid(const CaConfig* c)
{
    u32 i;
    if (c->move_dead > 40 || c->camera_dead > 40 || c->trigger < 5 || c->trigger > 95 || c->sensitivity < 25 ||
        c->sensitivity > 200 || c->invert_y > 1 || c->radial_move > 1 || c->radial_camera > 1 ||
        c->rumble_strength > 100 || !c->binding[0] || !c->binding[1] || c->binding[0] == c->binding[1])
        return 0;
    for (i = 0; i < CA_ACTIONS; i++)
        if (c->binding[i] > CA_SOURCES)
            return 0;
    return 1;
}
static float ca_axis(int raw, u32 dead, u32 gain)
{
    float v = (float)raw / (raw < 0 ? 32768.0f : 32767.0f), d = (float)dead * .01f;
    float a = v < 0 ? -v : v;
    if (a <= d)
        return 0.0f;
    a = (a - d) / (1.0f - d) * (float)gain * .01f;
    if (a > 1.0f)
        a = 1.0f;
    return v < 0 ? -a : a;
}
/* Scale before taking the length: Newton iteration stays in [1,2] and
   avoids a freestanding CRT sqrt dependency even for tiny stick values. */
static float ca_unit(int raw)
{
    return (float)raw / (raw < 0 ? 32768.0f : 32767.0f);
}
static float ca_length(float x, float y)
{
    float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, m = ax > ay ? ax : ay, q, r;
    u32 i;
    if (m == 0)
        return 0;
    ax /= m;
    ay /= m;
    q = ax * ax + ay * ay;
    r = 1.5f;
    for (i = 0; i < 4; i++)
        r = (r + q / r) * .5f;
    return m * r;
}
static void ca_stick(int raw_x, int raw_y, u32 dead, u32 gain, u32 radial, float* x, float* y)
{
    float vx, vy, len, d, m, scale;
    if (!radial)
    {
        *x = ca_axis(raw_x, dead, gain);
        *y = ca_axis(raw_y, dead, gain);
        return;
    }
    vx = ca_unit(raw_x);
    vy = ca_unit(raw_y);
    len = ca_length(vx, vy);
    d = (float)dead * .01f;
    if (len <= d)
    {
        *x = *y = 0;
        return;
    }
    m = (len - d) / (1.0f - d) * (float)gain * .01f;
    if (m > 1)
        m = 1;
    scale = m / len;
    *x = vx * scale;
    *y = vy * scale;
}
static u32 ca_sources(const u8* b, const short* a, u32 threshold)
{
    u32 i, bits = 0;
    for (i = 0; i < 26; i++)
        if (b[i])
            bits |= 1u << i;
    for (i = 0; i < 2; i++)
        if ((int)a[4 + i] * 100 > (int)threshold * 32767)
            bits |= 1u << (26 + i);
    return bits;
}
static u32 ca_actions(const CaConfig* c, u32 bits)
{
    u32 i, m = 0;
    for (i = 0; i < CA_ACTIONS; i++)
        if (c->binding[i] && (bits & (1u << (c->binding[i] - 1))))
            m |= ca_masks[i];
    return m;
}
static void ca_publish(CaState* s, u32 held, float x, float y, float rx, float ry, int present)
{
    u32 old = s->held;
    s->held = held;
    s->not_held = ~held;
    s->pressed = held & ~old;
    s->released = old & ~held;
    s->move_x = x;
    s->move_y = y;
    s->camera_x = rx;
    s->camera_y = ry;
    s->flags = present ? 1u : 0u;
}
/* Keep an absent slot enabled for one neutral delivery, then mark absent.
   Focus loss also delivers neutral; reconnect requires a neutral sample. */
static void ca_tick(CaState* s, int* armed, const CaConfig* c, int connected, int focus, u32 sources, const short* a)
{
    float x = 0, y = 0, rx = 0, ry = 0;
    u32 mask = 0;
    int present = connected || (s->flags && *armed != -1);
    if (!connected)
    {
        *armed = -1;
        ca_publish(s, 0, 0, 0, 0, 0, present);
        return;
    }
    if (*armed < 0)
        *armed = 0;
    if (!focus)
        *armed = 0;
    else
    {
        ca_stick(a[0], a[1], c->move_dead, 100, 1, &x, &y);
        ca_stick(a[2], a[3], c->camera_dead, c->sensitivity, c->radial_camera, &rx, &ry);
        if (c->invert_y)
            ry = -ry;
        mask = ca_actions(c, sources);
        if (!*armed)
        {
            if (!sources && x == 0 && y == 0 && rx == 0 && ry == 0)
                *armed = 1;
            mask = 0;
            x = y = rx = ry = 0;
        }
    }
    ca_publish(s, mask, x, y, rx, ry, 1);
}
