/* Identity-keyed sparse controller overrides. No fixed profile count. */
#define CA_PROFILE_VALUES (CA_ACTIONS + 8)
#define CA_SERIAL_MAX 128
#define CA_SECTION_MAX (11 + 32 + 8 + 2 * CA_SERIAL_MAX + 1)
typedef struct
{
    u8 data[16];
} CaGuid;
typedef struct
{
    CaGuid guid;
    u32 serial_len;
    u8 serial[CA_SERIAL_MAX];
} CaIdentity;
typedef struct CaProfile
{
    struct CaProfile* next;
    CaIdentity id;
    CaConfig config;
    u32 mask;
    int legacy;
} CaProfile;
typedef struct CaProfiles
{
    CaProfile* first;
} CaProfiles;
static const char* const ca_profile_keys[CA_PROFILE_VALUES] = {
    "Cancel",           "Confirm",           "Attack",        "PhotonArt",      "LockOn",       "SwitchWeapon",
    "PageLeft",         "PageRight",         "CharacterInfo", "FirstPerson",    "Select",       "Menu",
    "DpadUp",           "DpadRight",         "DpadDown",      "DpadLeft",       "MoveDeadZone", "CameraDeadZone",
    "TriggerThreshold", "CameraSensitivity", "InvertCameraY", "RadialMovement", "RadialCamera", "RumbleStrength"};
static int ca_guid_equal(const CaGuid* a, const CaGuid* b)
{
    u32 i;
    for (i = 0; i < 16; i++)
        if (a->data[i] != b->data[i])
            return 0;
    return 1;
}
static int ca_hex(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}
static int ca_guid_parse(const char* a, const char* b, CaGuid* g)
{
    u32 i, nonzero = 0;
    if (b - a != 32)
        return 0;
    for (i = 0; i < 16; i++)
    {
        int hi = ca_hex(a[2 * i]), lo = ca_hex(a[2 * i + 1]);
        if (hi < 0 || lo < 0)
            return 0;
        g->data[i] = (u8)((hi << 4) | lo);
        nonzero |= g->data[i];
    }
    return nonzero != 0;
}
static void ca_guid_format(const CaGuid* g, char* out)
{
    static const char hex[] = "0123456789abcdef";
    u32 i;
    for (i = 0; i < 16; i++)
    {
        out[i * 2] = hex[g->data[i] >> 4];
        out[i * 2 + 1] = hex[g->data[i] & 15];
    }
    out[32] = 0;
}
static u32 ca_profile_value(const CaConfig* c, u32 i)
{
    if (i < CA_ACTIONS)
        return c->binding[i];
    switch (i - CA_ACTIONS)
    {
    case 0:
        return c->move_dead;
    case 1:
        return c->camera_dead;
    case 2:
        return c->trigger;
    case 3:
        return c->sensitivity;
    case 4:
        return c->invert_y;
    case 5:
        return c->radial_move;
    case 6:
        return c->radial_camera;
    case 7:
        return c->rumble_strength;
    default:
        return 0;
    }
}
static int ca_profile_set(CaConfig* c, u32 i, u32 value)
{
    if (i < CA_ACTIONS)
    {
        if (value > CA_SOURCES)
            return 0;
        c->binding[i] = (u8)value;
        return 1;
    }
    switch (i - CA_ACTIONS)
    {
    case 0:
        c->move_dead = value;
        break;
    case 1:
        c->camera_dead = value;
        break;
    case 2:
        c->trigger = value;
        break;
    case 3:
        c->sensitivity = value;
        break;
    case 4:
        c->invert_y = value;
        break;
    case 5:
        c->radial_move = value;
        break;
    case 6:
        c->radial_camera = value;
        break;
    case 7:
        c->rumble_strength = value;
        break;
    default:
        return 0;
    }
    return 1;
}
static char ca_lower(char c)
{
    return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
}
static int ca_eq(const char* a, const char* b, const char* s)
{
    while (a < b && *s)
        if (ca_lower(*a++) != ca_lower(*s++))
            return 0;
    return a == b && !*s;
}
static int ca_prefix(const char* a, const char* b, const char* s)
{
    while (*s)
    {
        if (a == b || ca_lower(*a++) != ca_lower(*s++))
            return 0;
    }
    return 1;
}
static int ca_identity_equal(const CaIdentity* a, const CaIdentity* b)
{
    u32 i;
    if (!ca_guid_equal(&a->guid, &b->guid) || a->serial_len != b->serial_len)
        return 0;
    for (i = 0; i < a->serial_len; i++)
        if (a->serial[i] != b->serial[i])
            return 0;
    return 1;
}
static void ca_identity_serial(CaIdentity* id, const char* s)
{
    u32 n = 0;
    id->serial_len = 0;
    if (!s)
        return;
    while (n < CA_SERIAL_MAX && s[n])
    {
        id->serial[n] = (u8)s[n];
        n++;
    }
    if (n && (n < CA_SERIAL_MAX || !s[n]))
        id->serial_len = n;
}
static int ca_section_parse(const char* a, const char* b, CaIdentity* id)
{
    u32 n, i;
    if (!ca_prefix(a, b, "Controller."))
        return 0;
    a += 11;
    if (b - a < 32 || !ca_guid_parse(a, a + 32, &id->guid))
        return -1;
    a += 32;
    id->serial_len = 0;
    if (a == b)
        return 1;
    if (!ca_prefix(a, b, ".serial."))
        return -1;
    a += 8;
    n = (u32)(b - a);
    if (!n || n % 2 || n > 2 * CA_SERIAL_MAX)
        return -1;
    for (i = 0; i < n / 2; i++)
    {
        int hi = ca_hex(a[2 * i]), lo = ca_hex(a[2 * i + 1]);
        if (hi < 0 || lo < 0 || !(hi | lo))
            return -1;
        id->serial[i] = (u8)((hi << 4) | lo);
    }
    id->serial_len = n / 2;
    return 1;
}
static void ca_section_format(const CaIdentity* id, char* out)
{
    static const char hex[] = "0123456789abcdef", prefix[] = "Controller.", suffix[] = ".serial.";
    u32 i;
    for (i = 0; i < 11; i++)
        *out++ = prefix[i];
    ca_guid_format(&id->guid, out);
    out += 32;
    if (id->serial_len)
    {
        for (i = 0; i < 8; i++)
            *out++ = suffix[i];
        for (i = 0; i < id->serial_len; i++)
        {
            *out++ = hex[id->serial[i] >> 4];
            *out++ = hex[id->serial[i] & 15];
        }
    }
    *out = 0;
}
#define CA_NAME_MAX 256
/* Return the byte width of one valid, non-control UTF-8 scalar, or zero.
   Reject overlong sequences, surrogates, C0/C1 controls and out-of-range code points. */
static u32 ca_name_scalar(const char* a, const char* b)
{
    u32 n, i, cp, c;
    if (a == b)
        return 0;
    c = (u8)*a;
    if (c < 0x80)
        return c >= 0x20 && c != 0x7f ? 1u : 0u;
    if (c >= 0xc2 && c <= 0xdf)
    {
        n = 2;
        cp = c & 31u;
    }
    else if (c >= 0xe0 && c <= 0xef)
    {
        n = 3;
        cp = c & 15u;
    }
    else if (c >= 0xf0 && c <= 0xf4)
    {
        n = 4;
        cp = c & 7u;
    }
    else
        return 0;
    if (b - a < (int)n)
        return 0;
    for (i = 1; i < n; i++)
    {
        c = (u8)a[i];
        if ((c & 0xc0u) != 0x80u)
            return 0;
        cp = (cp << 6) | (c & 63u);
    }
    if ((n == 2 && cp < 0xa0u) || (n == 3 && cp < 0x800u) || (n == 4 && cp < 0x10000u) ||
        (cp >= 0xd800u && cp <= 0xdfffu) || cp > 0x10ffffu)
        return 0;
    return n;
}
static int ca_name_valid(const char* a, const char* b)
{
    u32 n;
    if (a == b || b - a > CA_NAME_MAX || *a == ' ' || b[-1] == ' ')
        return 0;
    while (a < b)
    {
        n = ca_name_scalar(a, b);
        if (!n)
            return 0;
        a += n;
    }
    return 1;
}
static CaProfile* ca_profile_lookup(const CaProfiles* p, const CaIdentity* id)
{
    CaProfile* q;
    for (q = p->first; q; q = q->next)
        if (ca_identity_equal(&q->id, id))
            return q;
    return 0;
}
static void ca_profile_overlay(CaConfig* out, const CaProfile* p)
{
    u32 i;
    if (p)
        for (i = 0; i < CA_PROFILE_VALUES; i++)
            if (p->mask & (1u << i))
                ca_profile_set(out, i, ca_profile_value(&p->config, i));
}
static void ca_profile_resolve(const CaProfiles* p, const CaIdentity* id, const CaConfig* base, CaConfig* out)
{
    CaIdentity model;
    u32 i;
    for (i = 0; i < 16; i++)
        model.guid.data[i] = id->guid.data[i];
    model.serial_len = 0;
    *out = *base;
    ca_profile_overlay(out, ca_profile_lookup(p, &model));
    if (id->serial_len)
        ca_profile_overlay(out, ca_profile_lookup(p, id));
}
/* allocator supplied by caller; game uses process heap, editor/tests use CRT */
typedef void* (*CaAlloc)(u32);
typedef void (*CaFree)(void*);
static void ca_profiles_free(CaProfiles* p, CaFree release)
{
    while (p->first)
    {
        CaProfile* q = p->first;
        p->first = q->next;
        release(q);
    }
}
static CaProfile* ca_profile_add(CaProfiles* p, const CaIdentity* id, CaAlloc alloc)
{
    CaProfile* q;
    u32 i;
    if (ca_profile_lookup(p, id))
        return 0;
    q = (CaProfile*)alloc(sizeof(*q));
    if (!q)
        return 0;
    for (i = 0; i < 16; i++)
        q->id.guid.data[i] = id->guid.data[i];
    q->id.serial_len = id->serial_len;
    for (i = 0; i < id->serial_len; i++)
        q->id.serial[i] = id->serial[i];
    q->mask = 0;
    q->legacy = 0;
    ca_defaults_init(&q->config);
    q->next = p->first;
    p->first = q;
    return q;
}
static int ca_decimal(const char** a, const char* b, u32* n)
{
    const char* s = *a;
    *n = 0;
    while (*a < b && **a >= '0' && **a <= '9')
    {
        if (*n > 200)
            return 0;
        *n = *n * 10 + (u32)(*(*a)++ - '0');
        if (*n > 200)
            return 0;
    }
    return *a != s;
}
static int ca_legacy_parse(const char* a, const char* b, CaIdentity* id, CaConfig* c)
{
    u32 i, n;
    if (b - a == 1 && *a == '0')
        return 0;
    if (b - a < 33 || a[32] != ',' || !ca_guid_parse(a, a + 32, &id->guid))
        return -1;
    id->serial_len = 0;
    a += 33;
    ca_defaults_init(c);
    for (i = 0; i < CA_PROFILE_VALUES; i++)
    {
        if (!ca_decimal(&a, b, &n) || !ca_profile_set(c, i, n))
            return -1;
        if (i + 1 < CA_PROFILE_VALUES && (a == b || *a++ != ','))
            return -1;
    }
    return a == b && ca_valid(c) ? 1 : -1;
}
static int ca_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}
#include "ini_reader.h"
/* Shared event consumer. Inheritance is validated only after all defaults and
   overrides have been read, independent of ordering in the file. */
typedef struct
{
    CaProfiles temp;
    CaProfile* current;
    CaAlloc allocate;
    CaFree release;
    u32 legacy_seen;
    int legacy, name_seen;
} CaProfileParser;
static void ca_profile_parser_init(CaProfileParser* p, CaAlloc allocate, CaFree release)
{
    p->temp.first = 0;
    p->current = 0;
    p->allocate = allocate;
    p->release = release;
    p->legacy_seen = 0;
    p->legacy = 0;
    p->name_seen = 0;
}
static int ca_profile_event(void* user, const char* section, const char* key, const char* value)
{
    CaProfileParser* p = (CaProfileParser*)user;
    CaIdentity id;
    CaConfig c;
    const char *eq, *v, *b;
    u32 i, n;
    int kind;
    if (!key)
    {
        const char* end = section + psu_ini_length(section);
        p->current = 0;
        p->name_seen = 0;
        p->legacy = ca_eq(section, end, "ControllerProfiles");
        kind = ca_section_parse(section, end, &id);
        if (kind < 0)
            return 0;
        if (kind > 0)
        {
            p->current = ca_profile_add(&p->temp, &id, p->allocate);
            if (!p->current)
                return 0;
        }
        return 1;
    }
    if (!p->current && !p->legacy)
        return 1;
    eq = key + psu_ini_length(key);
    v = value;
    b = v + psu_ini_length(v);
    if (p->legacy)
    {
        char k[] = "Profile1";
        CaProfile* q;
        for (i = 0; i < 8; i++)
        {
            k[7] = (char)('1' + i);
            if (ca_eq(key, eq, k))
                break;
        }
        if (i == 8)
            return 1;
        if (p->legacy_seen & (1u << i))
            return 0;
        p->legacy_seen |= 1u << i;
        kind = ca_legacy_parse(v, b, &id, &c);
        if (kind < 0)
            return 0;
        if (kind > 0)
        {
            q = ca_profile_add(&p->temp, &id, p->allocate);
            if (!q)
                return 0;
            q->legacy = 1;
            q->mask = (1u << CA_PROFILE_VALUES) - 1;
            q->config = c;
        }
        return 1;
    }
    if (ca_eq(key, eq, "Name"))
    {
        if (p->name_seen || !ca_name_valid(v, b))
            return 0;
        p->name_seen = 1;
        return 1;
    }
    for (i = 0; i < CA_PROFILE_VALUES; i++)
        if (ca_eq(key, eq, ca_profile_keys[i]))
            break;
    if (i == CA_PROFILE_VALUES)
        return 1;
    if (p->current->mask & (1u << i) || !ca_decimal(&v, b, &n) || v != b || !ca_profile_set(&p->current->config, i, n))
        return 0;
    p->current->mask |= 1u << i;
    return 1;
}
static int ca_profile_parser_commit(CaProfileParser* p, const CaConfig* base, CaProfiles* out)
{
    CaProfile* q;
    CaConfig c;
    for (q = p->temp.first; q; q = q->next)
    {
        ca_profile_resolve(&p->temp, &q->id, base, &c);
        if (!ca_valid(&c))
            return 0;
    }
    ca_profiles_free(out, p->release);
    out->first = p->temp.first;
    p->temp.first = 0;
    return 1;
}
static void ca_profile_parser_discard(CaProfileParser* p)
{
    ca_profiles_free(&p->temp, p->release);
}
static int ca_profiles_parse(const char* buf, u32 len, const CaConfig* base, CaProfiles* out, CaAlloc alloc,
                             CaFree release)
{
    CaProfileParser p;
    ca_profile_parser_init(&p, alloc, release);
    if (psu_ini_parse(buf, len, ca_profile_event, &p, alloc, release) || !ca_profile_parser_commit(&p, base, out))
    {
        ca_profile_parser_discard(&p);
        return 0;
    }
    return 1;
}
