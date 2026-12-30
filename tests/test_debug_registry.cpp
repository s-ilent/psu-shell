#include "../debug/tool_registry.h"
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
struct View
{
    int* count;
};
static void draw(const View& view)
{
    ++*view.count;
}
using Tools = debugui::Registry<View, 2>;
int main()
{
    Tools tools;
    HOST_CHECK(tools.size() == 0 && !tools.at(0) && !tools.find("render"));
    HOST_CHECK(!tools.add({"", "Rendering", "Graphics", draw}));
    HOST_CHECK(!tools.add({"render", "", "Graphics", draw}));
    HOST_CHECK(!tools.add({"render", "Rendering", "Graphics", nullptr}));
    HOST_CHECK(tools.add({"render", "Rendering", "Graphics", draw}));
    HOST_CHECK(!tools.add({"render", "Renamed", "Other", draw}));
    HOST_CHECK(tools.add({"timing", "Rendering", "Timing", draw}));
    HOST_CHECK(!tools.add({"overflow", "Extra", "System", draw}));
    HOST_CHECK(tools.size() == 2 && !tools.at(2) && !tools.at(static_cast<std::size_t>(-1)));
    HOST_CHECK(tools.find("render") == tools.at(0) && tools.find("timing") == tools.at(1));
    HOST_CHECK(tools.at(0)->title == "Rendering" && tools.at(1)->category == "Timing");
    HOST_CHECK(!tools.find("Rendering") && !tools.find("Render"));
    int calls = 0;
    for (std::size_t i = 0; i < tools.size(); ++i)
        tools.at(i)->draw({&calls});
    HOST_CHECK(calls == 2);
    std::puts("debug registry: identity, validation, bounds, order, capacity and dispatch PASS");
}
