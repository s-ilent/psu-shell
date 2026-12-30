#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace psuset
{
struct FeatureRequest
{
    std::string key, label;
    std::uint32_t bit;
    bool on;
};
template <class Expand>
std::string dependency_note(const std::vector<FeatureRequest>& features, std::string_view key, Expand expand)
{
    std::uint32_t requested = 0, target = 0;
    for (const auto& f : features)
    {
        if (f.on)
            requested |= f.bit;
        if (f.key == key)
            target = f.bit;
    }
    if (!target || !(expand(requested) & target))
        return {};
    std::string causes;
    for (const auto& f : features)
    {
        if (!f.on || f.bit == target || !(expand(f.bit) & target))
            continue;
        if (!causes.empty())
            causes += ", ";
        causes += f.label;
    }
    if (causes.empty())
        return {};
    return (requested & target ? "Also required by: " : "Requested automatically by: ") + causes +
           ". Runtime support still applies.";
}
} // namespace psuset
