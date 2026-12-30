#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <stdexcept>
#include <algorithm>
namespace psupad
{
// Arm only after neutral; a chord or focus loss must clear before retrying.
struct Capture
{
    std::uint32_t device = 0, started = 0, candidate = 0, since = 0;
    bool armed = false;
    void cancel()
    {
        *this = Capture{};
    }
    void begin(std::uint32_t id, std::uint32_t now)
    {
        cancel();
        device = id;
        started = now;
    }
    unsigned sample(std::uint32_t id, std::uint32_t now, std::uint32_t bits, bool focus)
    {
        if (!device)
            return 0;
        if (id != device || now - started >= 10000 || !focus)
        {
            cancel();
            return 0;
        }
        if (!bits)
        {
            armed = true;
            candidate = 0;
            return 0;
        }
        if (!armed)
            return 0;
        if (bits & (bits - 1))
        {
            armed = false;
            candidate = 0;
            return 0;
        }
        if (candidate != bits)
        {
            candidate = bits;
            since = now;
            return 0;
        }
        if (now - since < 35)
            return 0;
        unsigned n = 1;
        while (!(bits & 1))
        {
            bits >>= 1;
            ++n;
        }
        cancel();
        return n;
    }
};
struct RawLayout
{
    unsigned buttons = 0, axes = 0, hats = 0;
};
inline bool guid_valid(std::string_view s)
{
    return s.size() == 32 &&
           std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }) &&
           s.find_first_not_of('0') != s.npos;
}
inline std::vector<std::string> raw_sources(RawLayout r, bool analog, bool trigger)
{
    std::vector<std::string> v{""};
    if (!analog || trigger)
        for (unsigned i = 0; i < r.buttons; ++i)
            v.push_back("b" + std::to_string(i));
    if (!analog)
        for (unsigned i = 0; i < r.hats; ++i)
            for (unsigned d : {1, 2, 4, 8})
                v.push_back("h" + std::to_string(i) + "." + std::to_string(d));
    for (unsigned i = 0; i < r.axes; ++i)
    {
        auto a = "a" + std::to_string(i);
        if (analog)
        {
            v.push_back(a);
            v.push_back(a + "~");
        }
        if (!analog || trigger)
        {
            v.push_back("+" + a);
            v.push_back("-" + a);
        }
    }
    return v;
}
inline constexpr const char* targets[] = {
    "a",    "b",       "x",      "y",      "back",  "start", "leftstick", "rightstick", "leftshoulder", "rightshoulder",
    "dpup", "dpright", "dpdown", "dpleft", "leftx", "lefty", "rightx",    "righty",     "lefttrigger",  "righttrigger"};
inline constexpr const char* labels[] = {"South / cancel", "East / confirm", "West / attack",    "North / Photon Art",
                                         "Back",           "Start / menu",   "Left stick click", "Right stick click",
                                         "Left shoulder",  "Right shoulder", "D-pad up",         "D-pad right",
                                         "D-pad down",     "D-pad left",     "Left stick X",     "Left stick Y",
                                         "Right stick X",  "Right stick Y",  "Left trigger",     "Right trigger"};
inline std::string mapping(std::string_view guid, std::string_view name, RawLayout r, const std::vector<std::string>& v)
{
    if (!guid_valid(guid) || v.size() != 20 || v[0].empty() || v[1].empty() || v[0] == v[1])
        throw std::runtime_error("Map distinct South and East buttons first.");
    if (r.buttons > 64 || r.axes > 16 || r.hats > 8)
        throw std::runtime_error("Raw device exceeds mapping editor limits.");
    std::string out(guid);
    out += ',';
    for (unsigned char c : name)
    {
        if (out.size() >= 129)
            break;
        out += (c >= 32 && c < 127 && c != ',') ? char(c) : '_';
    }
    if (out.back() == ',')
        out += "Custom controller";
    out += ',';
    for (unsigned i = 0; i < 20; ++i)
    {
        auto allowed = raw_sources(r, i >= 14, i >= 18);
        if (std::find(allowed.begin(), allowed.end(), v[i]) == allowed.end())
            throw std::runtime_error("Invalid physical source for " + std::string(labels[i]));
        if (!v[i].empty())
        {
            out += targets[i];
            out += ':';
            out += v[i];
            out += ',';
        }
    }
    out += "platform:Windows,";
    return out;
}
// Replace only the matching GUID. Preserve other mapping records and comments.
inline std::string upsert(std::string_view old, std::string_view line)
{
    if (old.size() > 65536 || line.size() > 4096 || line.find_first_of("\r\n") != line.npos ||
        line.find('\0') != line.npos || line.size() < 34 || line[32] != ',' || !guid_valid(line.substr(0, 32)))
        throw std::runtime_error("Invalid controller mapping database.");
    std::string out;
    while (!old.empty())
    {
        auto n = old.find('\n');
        auto row = old.substr(0, n);
        if (row.size() < 33 || row[32] != ',' || row.substr(0, 32) != line.substr(0, 32))
        {
            out += row;
            out += '\n';
        }
        if (n == old.npos)
            break;
        old.remove_prefix(n + 1);
    }
    out += line;
    out += '\n';
    if (out.size() > 65536)
        throw std::runtime_error("Controller mapping database is full.");
    return out;
}
} // namespace psupad
