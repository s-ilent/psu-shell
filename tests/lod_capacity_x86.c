/* Executes isolated original x86 bank algorithms in a Linux i386 harness.
 * No game startup, Windows services, or drawing/resource allocation. */
typedef unsigned int u32;
typedef unsigned char u8;
extern void reset_bank(void*), trim(void*), set_limits(u32, u32), set_pool(u32), set_reserve(u32);
extern u32 insert(void*, u32, u32, u32, float), lookup(void*, u32), rank(u32), swap_bank(void*);
extern void consume(void*);
static void finish(u32 status)
{
    __asm__ volatile("int $0x80" ::"a"(1), "b"(status) : "memory");
    __builtin_unreachable();
}
#define CHECK(v)                                                                                                       \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(v))                                                                                                      \
            finish(__LINE__);                                                                                          \
    } while (0)
#define WORD(a) (*(volatile u32*)(a))
static u32 raw[0x1398 / 4 + 2];
static u32 manager[0x44 / 4], nbl[0x5c / 4];
static u32 bank(void* obj, u32 i)
{
    return (u32)obj + 0x50 + 0x9a0 * i;
}
static u32 count_nodes(u32 b, u32 kind)
{
    u32 head = b + 0x964 + kind * 20, p = WORD(head + 16), prev = head, n = 0;
    while (p)
    {
        CHECK(p >= b + 4 && p < b + 0x964 && (p - b - 4) % 20 == 0 && n < 120);
        CHECK(WORD(p + 12) == prev);
        prev = p;
        p = WORD(p + 16);
        ++n;
    }
    CHECK(WORD(head + 12) == (n ? prev : 0));
    return n;
}
void _start(void)
{
    void* obj = raw + 1;
    raw[0] = 0x13572468;
    raw[sizeof(raw) / 4 - 1] = 0x24681357;
    WORD((u32)obj + 0x1390) = 0x11223344;
    WORD((u32)obj + 0x1394) = 0x55667788;
    WORD((u32)obj + 0x48) = 1;
    WORD((u32)obj + 0x4c) = 0;
    WORD(0xd5d9ec) = (u32)obj;
    reset_bank((void*)bank(obj, 0));
    reset_bank((void*)bank(obj, 1));
    for (u32 pass = 0; pass < 4; ++pass)
    {
        u32 i = WORD((u32)obj + 0x48), b = bank(obj, i), other = bank(obj, 1 - i);
        CHECK(!WORD(b));
        // Fill 120 records at equal priority. Smaller distance ranks first.
        for (u32 j = 0; j < 120; ++j)
            CHECK(insert(obj, 0, 1000 + j, 1, (float)(120 - j)));
        CHECK(WORD(b) == 120 && count_nodes(b, 0) == 120);
        CHECK(WORD(WORD(b + 0x974)) == 1119);
        CHECK(insert(obj, 0, 2000, 0, 0.f)); // evict the worst record
        CHECK(WORD(b) == 120 && count_nodes(b, 0) == 120 && WORD(WORD(b + 0x974)) == 2000);
        set_limits(88, 64);
        CHECK(WORD(0x96bd5c) == 88 && WORD(0x96bd60) == 32);
        trim(obj);
        CHECK(count_nodes(b, 0) == 88 && count_nodes(b, 1) == 32 && count_nodes(b, 2) == 0);
        CHECK(swap_bank(obj) == b);
        CHECK(WORD((u32)obj + 0x48) == 1 - i && WORD((u32)obj + 0x4c) == i && !WORD(other));
        CHECK(lookup(obj, 2000) == 0 && rank(2000) == 0);
        CHECK(lookup(obj, 1000) == 3 && rank(1000) == 0xffffffffu);
        CHECK(rank(1001) == 119);
        // Run the original external consumer using a synthetic manager. Its
        // game-object lookup and final resource callback are test stubs.
        manager[0x28 / 4] = (u32)nbl;
        WORD(0xd5de9c) = (u32)manager;
        consume((void*)b);
        CHECK(WORD(0x00e00000) == 88 * (pass + 1));
        WORD(0xd5de9c) = 0;
        CHECK(raw[0] == 0x13572468 && raw[sizeof(raw) / 4 - 1] == 0x24681357);
        CHECK(WORD((u32)obj + 0x1390) == 0x11223344 && WORD((u32)obj + 0x1394) == 0x55667788);
    }
    set_pool(200);
    CHECK(WORD(0x96d02c) == 96);
    set_reserve(96);
    CHECK(WORD(0x96d030) == 96);
    set_pool(0);
    CHECK(WORD(0x96d02c) == 6);
    finish(0);
}
