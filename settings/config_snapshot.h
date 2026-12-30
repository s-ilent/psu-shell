#pragma once
#include "../third_party/shaderwall-ui/ui_document.h"
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace psuset
{
// Own the next schema and document together: a failed read must not publish
// a new field list paired with the previous base/draft.
struct ConfigSnapshot
{
    std::vector<Field> fields;
    swui::Document<std::vector<Value>> doc;
};
template <class Read>
ConfigSnapshot make_config_snapshot(std::vector<Field> fields, const std::optional<std::string>& bytes, Read read)
{
    std::vector<Value> values;
    values.reserve(fields.size());
    for (const auto& f : fields)
        values.push_back(read(f));
    ConfigSnapshot next;
    next.fields = std::move(fields);
    next.doc.load_value(bytes, values);
    return next;
}
template <class Fallback>
ConfigSnapshot make_plugin_snapshot(const std::optional<std::string>& bytes, const PluginIni& parsed, Fallback fallback)
{
    auto fields = plugin_fields();
    describe_plugin_graphics(fields);
    psupad::discover_fields(fields, parsed);
    auto next = make_config_snapshot(std::move(fields), bytes, [&](const Field& f)
                                     { return parsed.error ? fallback(f) : parsed.get(f.section, f.key); });
    psupad::migrate_profiles(next.fields, next.doc.base, next.doc.draft);
    return next;
}
// The already-parsed candidate is usable only if those exact bytes were
// installed. Never publish it as clean after another writer changed the file.
inline void require_committed_bytes(const std::optional<std::string>& actual,
                                    const std::optional<std::string>& expected)
{
    if (!expected || actual != expected)
        throw std::runtime_error("Configuration was replaced, but readback changed; reload before saving again.");
}
} // namespace psuset
