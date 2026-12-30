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
#include <optional>
#include <string>
#include <vector>
#include <cstring>
namespace psuset
{
using Value = std::optional<std::string>;
}
namespace native_parser
{
using u32 = unsigned;
using u8 = unsigned char;
#include "../core/controller_actions.h"
#include "../core/controller_profiles.h"
} // namespace native_parser
#include "../settings/plugin_ini_writer.h"
using namespace psuset;
int main()
{
    const std::string original = "\xef\xbb\xbf; title\r\n[FeATures] \r\n  UI \t= 1 \t\r\n# "
                                 "keep\nTurbo=1\n[future]\nOpaque=a ; b # c\nEmpty= \n; last";
    auto next = PluginIniWriter(original).apply({{"features", "UI", "0"},
                                                 {"Features", "Turbo", {}},
                                                 {"Features", "Bloom", "1"},
                                                 {"future", "Empty", "x"},
                                                 {"New", "Name", "日本語 🎮"}});
    const std::string expected =
        "\xef\xbb\xbf; title\r\n[FeATures] \r\n  UI \t= 0 \t\r\n# keep\nBloom=1\n[future]\nOpaque=a ; b # c\nEmpty= "
        "x\n; last\r\n[New]\r\nName=日本語 🎮\r\n";
    HOST_CHECK(next == expected);
    PluginIni parsed(next);
    HOST_CHECK(!parsed.error && parsed.get("features", "UI") == "0" && !parsed.get("Features", "Turbo") &&
           parsed.get("Future", "Opaque") == "a ; b # c" && parsed.get("New", "Name") == "日本語 🎮");
    HOST_CHECK(PluginIniWriter(original).apply({}) == original);
    const std::string audio = "[Features]\nUI=1\nSpatialElevation=1\nAudioDiagnostics=1\n[Audio]\nSpeakerCompatibility="
                              "1\nEffectsVolume=100\n";
    HOST_CHECK(PluginIniWriter(audio).apply({{"Features", "UI", "0"}}) ==
           "[Features]\nUI=0\nSpatialElevation=1\nAudioDiagnostics=1\n[Audio]\nSpeakerCompatibility=1\nEffectsVolume="
           "100\n");
    HOST_CHECK(PluginIniWriter("[a]\nX=1").apply({{"a", "X", "2"}}) == "[a]\nX=2");
    HOST_CHECK(PluginIniWriter("[a]\nX=1").apply({{"a", "Y", "2"}}) == "[a]\nX=1\nY=2\n");
    HOST_CHECK(PluginIniWriter("").apply({{"a", "x", ""}}) == "[a]\r\nx=\r\n");
    HOST_CHECK(PluginIniWriter("\xef\xbb\xbf").apply({{"a", "x", "1"}}) == "\xef\xbb\xbf"
                                                                       "[a]\r\nx=1\r\n");
    HOST_CHECK(PluginIniWriter("[a]\nX=1\n[b]\nQ=1\n[A]\nZ=3\n").apply({{"a", "Y", "2"}}) ==
           "[a]\nX=1\n[b]\nQ=1\n[A]\nZ=3\nY=2\n");
    HOST_CHECK(PluginIniWriter("[a]\nX=1\nX=2\n").apply({{"a", "Y", "3"}}) == "[a]\nX=1\nX=2\nY=3\n");
    auto rejects = [](auto work)
    {
        try
        {
            work();
            return false;
        }
        catch (const std::exception&)
        {
            return true;
        }
    };
    HOST_CHECK(rejects([] { PluginIniWriter("[a]\nX=1\nx=2").apply({{"A", "X", "3"}}); }));
    HOST_CHECK(rejects([] { PluginIniWriter("[a] garbage\n").apply({}); }));
    HOST_CHECK(rejects([] { PluginIniWriter("").apply({{"A", "X", "1\n[Y]"}}); }));
    HOST_CHECK(rejects([] { PluginIniWriter("").apply({{"A", "X", "1"}, {"a", "x", "2"}}); }));
    HOST_CHECK(rejects([] { PluginIniWriter("").apply({{"A", "X", std::string(PSU_INI_CAP, 'q')}}); }));
    const std::string good = "日本語 🎮 \"pad\" #1; A";
    HOST_CHECK(native_parser::ca_name_valid(good.data(), good.data() + good.size()));
    for (const std::string bad :
         {"\xc0\xaf", "\xed\xa0\x80", "\xf4\x90\x80\x80", "\xe3\x81", "\xc2\x85", "\x7f", " \xe3\x81\x82", "name "})
        HOST_CHECK(!native_parser::ca_name_valid(bad.data(), bad.data() + bad.size()));
    std::string long_name(256, 'x');
    HOST_CHECK(native_parser::ca_name_valid(long_name.data(), long_name.data() + long_name.size()));
    long_name += 'x';
    HOST_CHECK(!native_parser::ca_name_valid(long_name.data(), long_name.data() + long_name.size()));
    // Own the input even if the caller constructed the writer from a temporary.
    PluginIniWriter owned(std::string("[a]\nX=1\n"));
    HOST_CHECK(owned.apply({{"a", "X", "2"}}) == "[a]\nX=2\n");
    unsigned matrix = 0;
    for (const std::string bom : {"", "\xef\xbb\xbf"})
        for (const std::string eol : {"\n", "\r\n"})
            for (const std::string prefix : {"X=", "  x = ", "\tX\t=\t"})
                for (const std::string old : {"", "1"})
                    for (const std::string suffix : {"", " \t"})
                        for (const std::string final : std::vector<std::string>{"", eol})
                        {
                            const std::string head = bom + "; untouched" + eol + "[a]" + eol;
                            const std::string tail = "[Future]" + eol + "Opaque=日本語 #;" + final;
                            const auto input = head + prefix + old + suffix + eol + tail;
                            const auto want = head + prefix + (old.empty() ? suffix : "") + "2" +
                                              (old.empty() ? "" : suffix) + eol + tail;
                            HOST_CHECK(PluginIniWriter(input).apply({{"A", "X", "2"}}) == want);
                            HOST_CHECK(PluginIniWriter(input).apply({{"a", "x", {}}}) == head + tail);
                            ++matrix;
                        }
    HOST_CHECK(matrix == 96);
    std::cout << matrix
              << " edit combinations; located INI edits, byte preservation, CRLF/LF/BOM, duplicate rejection, UTF-8 "
                 "names and size limits PASS\n";
}
