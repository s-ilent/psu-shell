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
#include <cstring>
namespace psuset
{
using Value = std::optional<std::string>;
}
namespace native_parser
{
using u32 = unsigned;
#include "../core/ini_reader.h"
} // namespace native_parser
#include "../settings/plugin_ini.h"
int main()
{
    using psuset::PluginIni;
    const std::string section = "Controller." + std::string(32, '1') + ".serial." + std::string(256, 'a');
    PluginIni p("\xef\xbb\xbf; keep this\r\n[" + section +
                "] \r\n  Name = desk pad \r\nRumbleStrength=30\n[Features]\nUI=1\n[features]\nUI=0\n[Other]\nOpaque=a "
                "; b # c\nEmpty=");
    HOST_CHECK(!p.error && p.sections.size() == 4 && p.get(section, "name") == "desk pad" &&
           p.get(section, "RumbleStrength") == "30");
    HOST_CHECK(p.get("FEATURES", "ui") == "1" && p.get("other", "opaque") == "a ; b # c" && p.get("Other", "Empty") == "" &&
           !p.get("Other", "Missing"));
    PluginIni long_line("[Other]\nOpaque=" + std::string(64000, 'x'));
    HOST_CHECK(!long_line.error && long_line.get("Other", "Opaque")->size() == 64000);
    PluginIni malformed("[Features]\nUI=1\nbroken\n");
    HOST_CHECK(malformed.error == 3 && malformed.get("Features", "UI") == "1");
    PluginIni invalid_section("[Features] junk\nUI=1\n");
    HOST_CHECK(invalid_section.error == 1);
    PluginIni colon("[Features]\nUI:1");
    HOST_CHECK(colon.error == 2);
    PluginIni nul(std::string("[Other]\nX=\0Y", 12));
    HOST_CHECK(nul.error == -3);
    PluginIni too_big(std::string(PSU_INI_CAP + 1, 'x'));
    HOST_CHECK(too_big.error == -3);
    PluginIni unicode("[Other]\nText=\xe6\x97\xa5\xe6\x9c\xac");
    HOST_CHECK(!unicode.error && unicode.get("Other", "Text") == "\xe6\x97\xa5\xe6\x9c\xac");
    std::cout << "Shared INI editor read: BOM, line endings, long identities/values, unknowns, empty/missing, "
                 "duplicate visibility, errors and UTF-8 bytes PASS\n";
}
