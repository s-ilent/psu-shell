#include "../settings/keyboard_listen.h"
#include <cassert>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <cstdio>
#include <set>
#include <string>

int main()
{
    using namespace psuset;
    auto eq = [](unsigned scan, bool ext, unsigned vk, const char* expected)
    {
        const auto key = keyboard_token(scan, ext, vk);
        HOST_CHECK(key && std::string(key) == expected);
    };
    eq(0x1c, false, 0x0d, "RETURN");
    eq(0x1c, true, 0x0d, "NUMPADENTER");
    eq(0x1d, false, 0x11, "LCONTROL");
    eq(0x1d, true, 0x11, "RCONTROL");
    eq(0x38, false, 0x12, "LMENU");
    eq(0x38, true, 0x12, "RMENU");
    eq(0x2a, false, 0x10, "LSHIFT");
    eq(0x36, false, 0x10, "RSHIFT");
    eq(0x48, false, 0x26, "NUMPAD8");
    eq(0x48, true, 0x26, "UP");
    eq(0x53, false, 0x2e, "DECIMAL");
    eq(0x53, true, 0x2e, "DELETE");
    eq(0x45, true, 0x90, "NUMLOCK");
    eq(0x45, false, 0x13, "PAUSE");
    eq(0, false, 0x2c, "SYSRQ");
    eq(0x11, false, 0x5a, "W");
    eq(1, false, 0x1b, "ESCAPE");
    HOST_CHECK(!keyboard_token(0, false, 0));
    HOST_CHECK(!keyboard_token(0x5b, true, 0x5b));
    std::set<std::string> names;
    for (unsigned scan = 0; scan < 128; ++scan)
        for (bool extended : {false, true})
            if (auto key = keyboard_token(scan, extended, 0))
                HOST_CHECK(names.insert(key).second);
    KeyboardListen capture;
    HOST_CHECK(!capture.active(0));
    capture.begin(3, 100);
    HOST_CHECK(capture.active(100) && capture.row == 3 && capture.active(10099));
    HOST_CHECK(!capture.active(10100) && capture.row == -1);
    capture.begin(1, 20000);
    capture.cancel();
    HOST_CHECK(!capture.active(20000));
    std::printf("Keyboard: %zu distinct scan tokens, modifiers/numpad/navigation, special keys and timeout PASS\n",
                names.size());
}
