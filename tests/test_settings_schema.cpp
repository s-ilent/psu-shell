#include "../settings/schema.h"
#include <cassert>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <set>
#include <cstdio>
int main()
{
    using namespace psuset;
    const auto k = parse_line("Keyboard\tkeyboard\tPL_MOVE_F\tForward\t=None;W=W\tW\t");
    HOST_CHECK(k.choices.size() == 2 && k.choices[0].value.empty() && k.choices[1].value == "W");
    HOST_CHECK(allowed(k, std::nullopt) && allowed(k, Value("")) && allowed(k, Value("W")) && !allowed(k, Value("X")));
    HOST_CHECK(Value("") != std::nullopt);
    auto fields = plugin_fields();
    HOST_CHECK(fields.size() == 58);
    std::set<std::string> keys;
    for (const auto& f : fields)
    {
        HOST_CHECK(keys.insert(f.section + "/" + f.key).second);
        HOST_CHECK(allowed(f, Value(f.defaults)));
    }
    HOST_CHECK(fields[2].choices.size() == 51 && allowed(fields[2], Value("50")) && allowed(fields[2], Value("100")) &&
           !allowed(fields[2], Value("101")));
    for (const auto* bad :
         {"", "a\tb", "a\tb\tc\td\tbroken\t0\t", "a\tb\tc\td\t9..2\t0\t", "a\tb\tc\td\t0..100000\t0\t"})
    {
        bool rejected = false;
        try
        {
            parse_line(bad);
        }
        catch (const std::exception&)
        {
            rejected = true;
        }
        HOST_CHECK(rejected);
    }
    std::puts("Settings schema: defaults, IDs, ranges, unset vs empty and malformed TSV PASS");
}
