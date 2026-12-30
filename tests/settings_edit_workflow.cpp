#include "../settings/edit_history.h"
#include "../settings/binding_conflicts.h"
#include "../settings/dependency_notes.h"
#include "../settings/portable_settings.h"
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

using namespace psuset;
struct Choice
{
    std::string value, label;
};
struct Field
{
    std::string page, section, key, label, defaults;
    std::vector<Choice> choices;
};
static void history()
{
    EditHistory h;
    EditState initial{{"W"}, {"0"}};
    h.reset(initial);
    EditState preset{{"A"}, {"1", "120"}};
    h.observe(preset);
    HOST_CHECK(h.can_undo() && !h.can_redo());
    HOST_CHECK(h.undo() == std::optional<EditState>(initial));
    HOST_CHECK(h.redo() == std::optional<EditState>(preset));
    EditState drag = preset;
    for (unsigned i = 0; i < 100; ++i)
    {
        drag.plugin[1] = std::to_string(i);
        h.observe(drag, 9);
    }
    h.observe(drag);
    HOST_CHECK(h.undo() == std::optional<EditState>(preset));
    HOST_CHECK(h.redo() == std::optional<EditState>(drag));
    auto profile = drag;
    profile.plugin.resize(10);
    profile.plugin[9] = "New profile";
    h.observe(profile);
    HOST_CHECK(h.undo() == std::optional<EditState>(drag));
    auto padded = drag;
    padded.plugin.resize(10);
    h.observe(padded);
    HOST_CHECK(h.can_redo());
    HOST_CHECK(h.redo() == std::optional<EditState>(profile));
    HOST_CHECK(h.undo() == std::optional<EditState>(drag));
    drag.game[0] = "";
    h.observe(drag);
    HOST_CHECK(!h.can_redo());
    h.reset(initial);
    HOST_CHECK(!h.can_undo() && !h.can_redo());
    for (unsigned i = 0; i < 100; ++i)
    {
        auto next = initial;
        next.plugin[0] = std::to_string(i + 1);
        h.observe(next);
    }
    unsigned count = 0;
    while (h.undo())
        ++count;
    HOST_CHECK(count == 64);
    count = 0;
    while (h.redo())
        ++count;
    HOST_CHECK(count == 64);
}
static void conflicts()
{
    const std::vector<Choice> keys{{"", "None"}, {"W", "W"}, {"0", "0"}};
    const std::vector<Choice> buttons{{"0", "None"}, {"1", "One"}, {"2", "Two"}};
    const std::vector<Field> f{{"Keyboard", "keyboard", "A", "Forward", "W", keys},
                               {"Keyboard", "keyboard", "B", "Other", "W", keys},
                               {"Keyboard", "keyboard", "C", "Zero", "0", keys},
                               {"Gamepad", "gamepad1", "BUTTON_A", "Cancel", "2,1,1", buttons},
                               {"Gamepad", "gamepad1", "BUTTON_B", "Confirm", "1,2,2", buttons},
                               {"Gamepad", "gamepad1", "STICK2_INPUT_X", "Axis", "1", buttons},
                               {"Controller", "Controller", "Attack", "Attack", "1", buttons},
                               {"Controller", "Controller", "LockOn", "Lock-on", "1", buttons},
                               {"Controller", "Controller", "Select", "Select", "0", buttons}};
    EditValues v(f.size());
    auto c = binding_conflicts(f, v, {0, 1, 2});
    HOST_CHECK(c[0] == "Other" && c[1] == "Forward" && c[2].empty());
    v[1] = "";
    c = binding_conflicts(f, v, {0, 1, 2});
    HOST_CHECK(c[0].empty());
    v[1] = "0";
    c = binding_conflicts(f, v, {0, 1, 2});
    HOST_CHECK(c[2] == "Other");
    v[5] = "1";
    c = binding_conflicts(f, v, {3, 4, 5});
    HOST_CHECK(c[3].empty() && c[4].empty() && c[5].empty());
    v[4] = "1";
    c = binding_conflicts(f, v, {3, 4, 5});
    HOST_CHECK(c[3] == "Confirm" && c[4] == "Cancel" && c[5].empty());
    c = binding_conflicts(f, v, {6, 7, 8});
    HOST_CHECK(c[6] == "Lock-on" && c[7] == "Attack" && c[8].empty());
    v[7] = "0";
    c = binding_conflicts(f, v, {6, 7, 8});
    HOST_CHECK(c[6].empty() && c[7].empty() && c[8].empty());
    v[7] = "unknown";
    HOST_CHECK(!effective_binding(f[7], v[7]));
}
static void dependencies()
{
    // Isolated presentation fixture; the real expansion is exercised by
    // test_settings_contract.cpp, not replaced by this simple function.
    std::vector<FeatureRequest> features{
        {"target", "Target", 1, false}, {"a", "Cause A", 2, true}, {"b", "Cause B", 4, true}};
    auto expand = [](uint32_t bits) { return bits | ((bits & 6) ? 1u : 0u); };
    HOST_CHECK(dependency_note(features, "target", expand) ==
           "Requested automatically by: Cause A, Cause B. Runtime support still applies.");
    features[0].on = true;
    HOST_CHECK(dependency_note(features, "target", expand).find("Also required by:") == 0);
    features[1].on = features[2].on = false;
    HOST_CHECK(dependency_note(features, "target", expand).empty());
    HOST_CHECK(dependency_note(features, "missing", expand).empty());
}
static void transfer()
{
    const std::vector<PortableEntry> entries{{false, "keyboard", "A", {}},
                                             {false, "keyboard", "B", ""},
                                             {true, "Graphics", "MSAASamples", "4"},
                                             {true, "Controller.abc", "Name", "Pad + 日本語"}};
    const auto encoded = encode_portable(entries);
    auto decoded = decode_portable(encoded);
    HOST_CHECK(encode_portable(decoded) == encoded && !decoded[0].value && decoded[1].value && decoded[1].value->empty());
    std::string crlf;
    for (char ch : encoded)
    {
        if (ch == '\n')
            crlf += '\r';
        crlf += ch;
    }
    HOST_CHECK(encode_portable(decode_portable(crlf)) == encoded);
    HOST_CHECK(encode_portable(decode_portable(encoded.substr(0, encoded.size() - 1))) == encoded);
    HOST_CHECK(!portable_field("ControllerProfiles", "Profile1") && !portable_field("Controller.abc", "RadialMovement") &&
           portable_field("Controller", "Attack"));
    auto rejects = [](const std::string& s)
    {
        bool bad = false;
        try
        {
            decode_portable(s);
        }
        catch (const std::runtime_error&)
        {
            bad = true;
        }
        HOST_CHECK(bad);
    };
    for (const auto* s : {"", "PSUSettings/2\nG\ts\tk\t+1\n", "PSUSettings/1\n", "PSUSettings/1\nX\ts\tk\t+1\n",
                          "PSUSettings/1\nG\t\tk\t+1\n", "PSUSettings/1\nG\ts\t\t+1\n", "PSUSettings/1\nG\ts\tk\t1\n",
                          "PSUSettings/1\nG\ts\tk\t-extra\n", "PSUSettings/1\nG\ts\tk\t+1\nG\ts\tk\t+2\n",
                          "PSUSettings/1\nP\ts\tk\t+bad\tvalue\n"})
        rejects(s);
    rejects(std::string(portable_cap + 1, 'x'));
    rejects("PSUSettings/1\nG\ts\tk\t+" + std::string(4097, 'x'));
    auto nul = encoded;
    nul.insert(nul.find("MSAASamples"), 1, '\0');
    rejects(nul);
    auto bad = entries;
    bad.push_back(entries[1]);
    bool rejected = false;
    try
    {
        encode_portable(bad);
    }
    catch (const std::runtime_error&)
    {
        rejected = true;
    }
    HOST_CHECK(rejected);
}
int main()
{
    history();
    conflicts();
    dependencies();
    transfer();
    std::puts("Settings workflow: bounded/coalesced paired history, profile append/undo, effective binding warnings, "
              "dependency presentation, transfer round-trip and malformed files PASS");
}
