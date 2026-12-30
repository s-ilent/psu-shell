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
#include <fstream>
#include <iterator>
#include <map>
#include <cstdio>
int main()
{
    using namespace psuset;
    std::ifstream in("settings/settings.tsv", std::ios::binary);
    HOST_CHECK(in);
    std::string text((std::istreambuf_iterator<char>(in)), {});
    auto fields = parse_schema(text);
    HOST_CHECK(fields.size() == 74);
    std::map<std::string, int> count;
    for (const auto& f : fields)
        ++count[f.page];
    HOST_CHECK(count.size() == 6 && count["Display"] == 5 && count["Graphics"] == 15 && count["Audio"] == 4 &&
           count["General"] == 3 && count["Keyboard"] == 30 && count["Gamepad"] == 17);
    auto find = [&](std::string_view key)
    {
        for (size_t i = 0; i < fields.size(); ++i)
            if (fields[i].key == key)
                return i;
        throw std::runtime_error("Missing key");
    };
    HOST_CHECK(fields[find("RESOLUTION")].choices.size() == 6);
    HOST_CHECK(fields[find("PL_MOVE_F")].choices.front().value.empty());
    std::vector<Value> initial(fields.size());
    initial[find("RESOLUTION")] = "5";
    auto keyboard = binding_preset(fields, initial, "Keyboard", 0);
    HOST_CHECK(keyboard[find("PL_MOVE_F")] == Value("W") && keyboard[find("RESOLUTION")] == Value("5"));
    HOST_CHECK(!keyboard[find("BUTTON_B")]);
    for (unsigned p = 0; p < 3; ++p)
    {
        auto pad = binding_preset(fields, keyboard, "Gamepad", p);
        HOST_CHECK(pad[find("BUTTON_B")] == Value(p == 0 ? "3" : p == 1 ? "4" : "1"));
        HOST_CHECK(pad[find("BUTTON_A")] == Value(p == 0 ? "4" : p == 1 ? "3" : "2"));
        HOST_CHECK(pad[find("PL_MOVE_F")] == Value("W"));
        for (size_t i = 0; i < fields.size(); ++i)
            if (fields[i].page == "Gamepad")
                HOST_CHECK(pad[i] == Value(split(fields[i].defaults, ',')[p]));
        validate_gamepad(fields, pad);
        pad[find("BUTTON_A")] = pad[find("BUTTON_B")];
        bool rejected = false;
        try
        {
            validate_gamepad(fields, pad);
        }
        catch (const std::exception&)
        {
            rejected = true;
        }
        HOST_CHECK(rejected);
        pad[find("BUTTON_A")] = "0";
        rejected = false;
        try
        {
            validate_gamepad(fields, pad);
        }
        catch (const std::exception&)
        {
            rejected = true;
        }
        HOST_CHECK(rejected);
    }
    bool rejected = false;
    try
    {
        parse_schema(text + text);
    }
    catch (const std::exception&)
    {
        rejected = true;
    }
    HOST_CHECK(rejected);
    rejected = false;
    try
    {
        binding_preset(fields, initial, "Gamepad", 3);
    }
    catch (const std::exception&)
    {
        rejected = true;
    }
    HOST_CHECK(rejected);
    std::puts("Original game schema: 74 fields, keyboard defaults, three gamepad presets, duplicate/invalid binding "
              "guards PASS");
}
