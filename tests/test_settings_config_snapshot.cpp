// Host fixture: use the production snapshot helper and Document, stub the
// schema, lexical parser, and profile operations to exercise sequencing.
// Real schema/parser/Windows replacement coverage lives in self_test.h.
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
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
namespace psuset
{
using Value = std::optional<std::string>;
struct Field
{
    std::string section, key, note;
};
struct PluginIni
{
    int error = 0;
    bool legacy = false, profile = false;
    mutable unsigned reads = 0;
    Value get(const std::string& section, const std::string& key) const
    {
        HOST_CHECK(!error);
        ++reads;
        if (section == "Graphics" && key == "Quality")
            return "8";
        if (section == "Controller" && key == "Name")
            return "Pad";
        if (section == "Legacy" && legacy)
            return "old";
        return {};
    }
};
inline std::vector<Field> plugin_fields()
{
    return {{"Graphics", "Quality", ""}, {"Graphics", "Empty", ""}, {"Legacy", "Profile", ""}};
}
inline void describe_plugin_graphics(std::vector<Field>& fields)
{
    fields.at(0).note = "Quality help";
}
} // namespace psuset
namespace psupad
{
inline void discover_fields(std::vector<psuset::Field>& fields, const psuset::PluginIni& parsed)
{
    HOST_CHECK(fields.at(0).note == "Quality help");
    if (parsed.profile)
        fields.push_back({"Controller", "Name", ""});
}
inline void migrate_profiles(std::vector<psuset::Field>& fields, std::vector<psuset::Value>& base,
                             std::vector<psuset::Value>& draft)
{
    HOST_CHECK(fields.size() == base.size() && base == draft);
    if (base.at(2) == psuset::Value("old"))
    {
        fields.push_back({"Migrated", "Name", ""});
        base.resize(fields.size());
        draft.resize(fields.size());
        draft[2].reset();
        draft.back() = "Migrated pad";
    }
}
} // namespace psupad
#include "../settings/config_snapshot.h"
int main()
{
    using namespace psuset;
    auto rejected = [](auto action)
    {
        try
        {
            action();
            return false;
        }
        catch (const std::runtime_error&)
        {
            return true;
        }
    };
    auto equal = [](const auto& a, const auto& b) { return a == b; };
    auto fallback = [](const Field&) -> Value { throw std::runtime_error("unexpected fallback"); };
    const Value bytes(std::string("candidate\0bytes", 15));
    PluginIni parsed;
    parsed.profile = true;
    auto prepared = make_plugin_snapshot(bytes, parsed, fallback);
    HOST_CHECK(parsed.reads == 4 && prepared.fields.size() == 4 && prepared.doc.original == bytes);
    HOST_CHECK(prepared.doc.loaded && !prepared.doc.repair && !prepared.doc.dirty(equal));
    HOST_CHECK(prepared.doc.base[0] == Value("8") && !prepared.doc.base[1] && prepared.doc.base[3] == Value("Pad"));
    HOST_CHECK(prepared.fields[0].note == "Quality help");
    require_committed_bytes(bytes, prepared.doc.original);
    auto current = std::move(prepared);
    HOST_CHECK(current.doc.original == bytes && current.doc.draft == current.doc.base);
    for (Value actual : {Value{}, Value(""), Value("candidate")})
        HOST_CHECK(rejected([&] { require_committed_bytes(actual, bytes); }));
    HOST_CHECK(rejected([&] { require_committed_bytes({}, {}); }));
    require_committed_bytes(Value(""), Value(""));
    PluginIni removed;
    auto next = make_plugin_snapshot(Value(""), removed, fallback);
    HOST_CHECK(next.fields.size() == 3 && next.doc.original == Value("") && !next.doc.dirty(equal));
    PluginIni legacy;
    legacy.legacy = true;
    auto migrated = make_plugin_snapshot(bytes, legacy, fallback);
    HOST_CHECK(migrated.fields.size() == 4 && migrated.doc.base[2] == Value("old") && !migrated.doc.draft[2]);
    HOST_CHECK(!migrated.doc.base[3] && migrated.doc.draft[3] == Value("Migrated pad") && migrated.doc.dirty(equal));
    PluginIni invalid;
    invalid.error = 1;
    unsigned reads = 0;
    auto repaired = make_plugin_snapshot(bytes, invalid,
                                         [&](const Field&) -> Value
                                         {
                                             ++reads;
                                             return {};
                                         });
    HOST_CHECK(reads == 3 && invalid.reads == 0 && repaired.doc.loaded && !repaired.doc.dirty(equal));
    auto saved = current.doc.draft;
    reads = 0;
    HOST_CHECK(rejected(
        [&]
        {
            current = make_plugin_snapshot(bytes, invalid,
                                           [&](const Field&) -> Value
                                           {
                                               if (++reads == 2)
                                                   throw std::runtime_error("injected read failure");
                                               return {};
                                           });
        }));
    HOST_CHECK(current.doc.draft == saved && current.fields.size() == 4);
    auto missing = make_config_snapshot(plugin_fields(), {}, [](const Field&) -> Value { return {}; });
    HOST_CHECK(!missing.doc.original && missing.doc.loaded && !missing.doc.dirty(equal));
    auto empty = make_config_snapshot(plugin_fields(), Value(""), [](const Field&) -> Value { return Value(""); });
    HOST_CHECK(empty.doc.original == Value("") && empty.doc.draft[0] == Value(""));
    std::puts("Config snapshot: exact bytes, schema change, profile migration, invalid-parser fallback, failed load "
              "isolation and missing/empty PASS");
    return 0;
}
