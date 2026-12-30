#include "../settings/departure.h"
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
#include <initializer_list>

int main()
{
    using namespace psuset;
    unsigned cases = 0;
    for (bool dirty : {false, true})
        for (auto choice : {DepartureChoice::Save, DepartureChoice::Discard, DepartureChoice::Cancel})
            for (bool save_succeeds : {false, true})
            {
                unsigned prompts = 0, saves = 0, departures = 0;
                const bool allowed = allow_departure(
                    dirty,
                    [&]
                    {
                        ++prompts;
                        return choice;
                    },
                    [&]
                    {
                        ++saves;
                        return save_succeeds;
                    });
                if (allowed)
                    ++departures;
                HOST_CHECK(prompts == unsigned(dirty));
                HOST_CHECK(saves == unsigned(dirty && choice == DepartureChoice::Save));
                HOST_CHECK(departures == unsigned(!dirty || choice == DepartureChoice::Discard ||
                                               (choice == DepartureChoice::Save && save_succeeds)));
                ++cases;
            }
    // Failed/unknown native dialog result is mapped to Cancel by the caller.
    HOST_CHECK(!allow_departure(true, [] { return static_cast<DepartureChoice>(99); }, [] { return true; }));
    std::printf("Settings departure: %u save/discard/cancel cases, invalid choice fails closed PASS\n", cases);
}
