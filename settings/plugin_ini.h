#pragma once
// The plugin INI is read using the same lexical parser as the game.
// The original game's INI continues to use the Windows profile API.
#include <cstdlib>
#include <exception>
#include <map>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
namespace psuset
{
struct PluginIni
{
    using Key = std::pair<std::string, std::string>;
    std::map<Key, std::string> values;
    std::vector<std::string> sections;
    int error = 0;
    std::exception_ptr callback_error;
    static std::string fold(std::string_view s)
    {
        std::string out(s);
        for (char& c : out)
            if (c >= 'A' && c <= 'Z')
                c = char(c - 'A' + 'a');
        return out;
    }
    static int event(void* user, const char* section, const char* key, const char* value)
    {
        auto& self = *static_cast<PluginIni*>(user);
        try
        {
            if (!key)
                self.sections.emplace_back(section);
            else
                self.values.try_emplace(Key{fold(section), fold(key)},
                                        value); // first value for repair; native validator rejects known duplicates
            return 1;
        }
        catch (...)
        {
            self.callback_error = std::current_exception();
            return 0;
        }
    }
    static void* allocate(unsigned n)
    {
        return std::malloc(n);
    }
    static void release(void* p)
    {
        std::free(p);
    }
    explicit PluginIni(std::string_view text)
    {
        if (text.size() > PSU_INI_CAP)
        {
            error = -3;
            return;
        }
        error = native_parser::psu_ini_parse(text.data(), unsigned(text.size()), event, this, allocate, release);
        if (callback_error)
            std::rethrow_exception(callback_error);
        if (error == -2)
            throw std::bad_alloc();
    }
    Value get(std::string_view section, std::string_view key) const
    {
        auto it = values.find(Key{fold(section), fold(key)});
        if (it == values.end())
            return {};
        return it->second;
    }
};
} // namespace psuset
