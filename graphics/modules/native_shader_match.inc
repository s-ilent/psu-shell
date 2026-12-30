/* Exact archive instruction identity, excluding D3D comment tokens. */
typedef struct
{
    const char* name;
    u32 pixel;
    const char* source;
    u32 bytes;
    const u32* words;
    u32 count;
} NSProgram;
#include "native_shader_source.inc"
static u32 ns_arity(u32 op)
{
    switch (op)
    {
    case 1:
    case 6:
    case 7:
        return 2;
    case 2:
    case 5:
    case 8:
    case 9:
    case 11:
    case 12:
    case 66:
        return 3;
    case 4:
    case 18:
    case 88:
        return 4;
    case 31:
        return 2;
    case 81:
        return 5;
    default:
        return 0;
    }
}
static int ns_match(const NSProgram* p, const u32* code, u32 count)
{
    u32 a = 1, b = 1, n, h, k, op;
    if (!p || !code || count < 2 || count > 4096 || code[0] != p->words[0])
        return 0;
    while (a < p->count && b < count)
    {
        h = code[b];
        op = h & 0xffffu;
        if (op == 0xfffeu)
        {
            n = (h >> 16) & 0x7fffu;
            if (n > count - b - 1)
                return 0;
            b += 1 + n;
            continue;
        }
        k = p->words[a];
        if (k == 0xffffu)
            return h == k && a + 1 == p->count && b + 1 == count;
        if (op != (k & 0xffffu))
            return 0;
        n = ns_arity(op);
        if (!n || n > count - b - 1 || n > p->count - a - 1)
            return 0;
        /* Some VS1.1 disassemblers retain D3D9 length bits. Only exact
         * zero or the known instruction arity are accepted for that field. */
        if (p->pixel)
        {
            if (h != k)
                return 0;
        }
        else if ((h & 0xf0ffffffu) != k || (((h >> 24) & 15u) != 0 && ((h >> 24) & 15u) != n))
            return 0;
        for (u32 i = 1; i <= n; i++)
            if (code[b + i] != p->words[a + i])
                return 0;
        a += n + 1;
        b += n + 1;
    }
    return 0;
}
static int ns_equal_name(const char* a, const char* b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
/* The manager's callback slot may have either archived callback program.
 * Do not accept unrelated equal-looking shader names as substitutes. */
static int ns_slot_name(const char* slot, const char* program)
{
    return ns_equal_name(slot, program) ||
           (ns_equal_name(slot, "SceneUserMatCallback") && ns_equal_name(program, "SceneUserMatCallback_Desert"));
}
