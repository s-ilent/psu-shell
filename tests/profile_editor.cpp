#include <cassert>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <algorithm>
#include "imgui.h"
namespace psuset
{
using Value = std::optional<std::string>;
struct Field
{
    std::string key, section, label, defaults;
};
inline bool allowed(const Field&, const Value&)
{
    return true;
}
inline int integer(const std::string& s)
{
    return std::stoi(s);
}
} // namespace psuset
struct Config
{
    std::vector<psuset::Field> fields;
    struct
    {
        std::vector<psuset::Value> base, draft;
    } doc;
};
namespace native_parser
{
using u32 = unsigned;
using u8 = unsigned char;
#include "../core/controller_actions.h"
#include "../core/controller_profiles.h"
} // namespace native_parser
// This fixture exercises the profile model, not ImGui rendering.
namespace swui { inline void help_tip(const char*) {} }
#include "../settings/controller_profile_ui.h"
int main()
{
    Config c;
    native_parser::CaConfig defaults;
    native_parser::ca_defaults_init(&defaults);
    for (unsigned n = 0; n < CA_PROFILE_VALUES; n++)
    {
        auto key = ProfileEditor::key(n);
        c.fields.push_back({key, "Controller", key, std::to_string(native_parser::ca_profile_value(&defaults, n))});
        c.doc.draft.push_back(std::nullopt);
    }
    c.doc.base = c.doc.draft;
    const std::string model = "Controller.01000000000000000000000000000000", unit = model + ".serial.4142";
    ProfileEditor editor;
    editor.create(c, model, "DualSense");
    ProfileEditor::Draft draft;
    std::string status;
    HOST_CHECK(editor.project(c, draft));
    auto before = draft;
    draft[0] = "2";
    draft[1] = "1";
    draft[16] = "9";
    draft[23] = "37";
    editor.commit(c, before, draft, status);
    HOST_CHECK(!c.doc.draft[0] && !c.doc.draft[1] && !c.doc.draft[16] && !c.doc.draft[23]);
    HOST_CHECK(c.doc.draft[ProfileEditor::field_index(c, model, "MoveDeadZone")] == "9");
    HOST_CHECK(editor.project(c, draft) && draft[0] == "2" && draft[1] == "1" && draft[16] == "9" && draft[23] == "37");
    before = draft;
    auto saved = c.doc.draft;
    draft[0] = "1";
    editor.commit(c, before, draft, status);
    HOST_CHECK(c.doc.draft == saved && !status.empty());
    editor.create(c, unit, "Desk controller");
    HOST_CHECK(editor.project(c, draft) && draft[16] == "9" && draft[23] == "37");
    before = draft;
    draft[23] = "15";
    editor.commit(c, before, draft, status);
    HOST_CHECK(c.doc.draft[ProfileEditor::field_index(c, unit, "RumbleStrength")] == "15");
    HOST_CHECK(!c.doc.draft[ProfileEditor::field_index(c, unit, "MoveDeadZone")]);
    c.doc.draft[ProfileEditor::field_index(c, model, "MoveDeadZone")] = "6";
    HOST_CHECK(editor.project(c, draft) && draft[16] == "6" && draft[23] == "15");
    editor.inherit_all(c);
    HOST_CHECK(editor.project(c, draft) && draft[23] == "37");
    editor.selected.clear();
    HOST_CHECK(editor.project(c, draft));
    before = draft;
    draft[16] = "12";
    editor.commit(c, before, draft, status);
    HOST_CHECK(c.doc.draft[16] == "12");
    editor.selected = unit;
    HOST_CHECK(editor.project(c, draft) && draft[16] == "6");
    Config legacy;
    for (unsigned i = 0; i < CA_PROFILE_VALUES; i++)
        legacy.fields.push_back(c.fields[i]);
    auto sections = psupad::discover_sections("[Controller.01000000000000000000000000000000]\r\nName=Pad\n[controller."
                                              "01000000000000000000000000000000]\n[Other]\n");
    HOST_CHECK(sections.size() == 1 && sections[0] == model);
    psupad::discover_fields(legacy.fields, "[ControllerProfiles]\n");
    legacy.doc.base.resize(legacy.fields.size());
    auto old = ProfileEditor::field_index(legacy, "ControllerProfiles", "Profile1");
    legacy.doc.base[old] =
        "01000000000000000000000000000000,1,2,3,4,10,11,27,28,8,9,5,7,12,15,13,14,8,12,25,125,1,1,0,45";
    legacy.doc.draft = legacy.doc.base;
    psupad::migrate_profiles(legacy.fields, legacy.doc.base, legacy.doc.draft);
    HOST_CHECK(legacy.doc.base[old] && !legacy.doc.draft[old]);
    auto strength = ProfileEditor::field_index(legacy, model, "RumbleStrength");
    HOST_CHECK(!legacy.doc.base[strength] && legacy.doc.draft[strength] == "45");
    HOST_CHECK(legacy.doc.base.size() == legacy.doc.draft.size() && legacy.fields.size() == legacy.doc.draft.size());
    std::cout << "profile draft isolation, sparse model/serial inheritance, invalid rejection, migration and canonical "
                 "section discovery PASS\n";
}
