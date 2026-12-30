#include "../settings/change_review.h"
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
#include <vector>
using Values = std::vector<std::optional<std::string>>;
struct Field
{
    std::string page, section, key = {};
};
int main()
{
    using namespace psuset;
    Values g = {"W", {}, "5"}, p = {"0", {}, "1"};
    Values ng = {"", "A", "5"}, np = {"1", {}, "1", {}, "Desk pad", {}};
    auto changes = review_changes(g, ng, p, np);
    HOST_CHECK(changes.size() == 4);
    HOST_CHECK(!changes[0].plugin && changes[0].index == 0 && !changes[1].plugin && changes[1].index == 1);
    HOST_CHECK(changes[2].plugin && changes[2].index == 0 && changes[3].plugin && changes[3].index == 4);
    HOST_CHECK(review_value(ng, 0) == Values::value_type("") && !review_value(g, 1) && !review_value(p, 4));
    HOST_CHECK(review_changes(ng, ng, np, np).empty());
    auto padding = p;
    padding.resize(100);
    HOST_CHECK(review_changes(g, g, p, padding).empty());
    auto removed = review_changes(ng, g, np, p);
    HOST_CHECK(removed.size() == 4 && removed.back().index == 4);
    HOST_CHECK(review_page(Field{"Gamepad", "gamepad1"}, false) == "Controller");
    HOST_CHECK(review_page(Field{"General", "system"}, false) == "Advanced");
    HOST_CHECK(review_page(Field{"", "Controller.abc"}, true) == "Controller");
    HOST_CHECK(review_page(Field{"", "ControllerProfiles"}, true) == "Controller");
    HOST_CHECK(review_page(Field{"Graphics", "Features"}, true) == "Graphics");
    unsigned cases = 0;
    const Values choices = {std::nullopt, "", "0", "1", "日本語"};
    for (auto a : choices)
        for (auto b : choices)
        {
            const auto c = review_changes(Values{a}, Values{b}, Values{}, Values{});
            HOST_CHECK(c.size() == size_t(a != b));
            ++cases;
        }
    const std::vector<Field> gf{{"Display", "screen", "RESOLUTION"}, {"Keyboard", "keyboard", "Move"}};
    const std::vector<Field> pf{{"Display", "Display", "Width"},          {"Display", "Display", "Height"},
                                {"Controller", "Controller", "Confirm"},  {"Controller", "Controller", "Cancel"},
                                {"Controller", "Controller.abc", "Name"}, {"Controller", "Controller.abc", "Attack"},
                                {"Graphics", "Features", "Bloom"}};
    const Values gb = {"5", "W"}, pb = {"1920", "1080", "2", "1", {}, {}, "0"};
    Values gd = {"4", "A"}, pd = {{}, {}, "1", "2", "Desk pad", "3", "1"};
    const auto groups = review_units(gf, pf, gb, gd, pb, pd);
    HOST_CHECK(groups.size() == 5);
    HOST_CHECK(review_unit(gf[0], false) == review_unit(pf[0], true));
    HOST_CHECK(review_unit(pf[0], true) == review_unit(pf[1], true));
    HOST_CHECK(review_unit(pf[2], true) == review_unit(pf[3], true));
    HOST_CHECK(review_unit(pf[4], true) == review_unit(pf[5], true));
    const auto restore = [&](std::string_view unit)
    {
        restore_review_unit(gf, gb, gd, false, unit);
        restore_review_unit(pf, pb, pd, true, unit);
    };
    restore("resolution");
    HOST_CHECK(gd[0] == gb[0] && pd[0] == pb[0] && pd[1] == pb[1] && gd[1] == "A" && pd[6] == "1");
    restore("confirm-cancel");
    HOST_CHECK(pd[2] == pb[2] && pd[3] == pb[3] && pd[4] == "Desk pad");
    restore("profile/Controller.abc");
    HOST_CHECK(!pd[4] && !pd[5] && pd[6] == "1" && gd[1] == "A");
    HOST_CHECK(review_units(gf, pf, gb, gd, pb, pd).size() == 2);
    restore(review_unit(gf[1], false));
    restore(review_unit(pf[6], true));
    HOST_CHECK(gd == gb && pd == pb);
    std::printf("Change review: paired documents, appended/removed profiles, unset vs empty, category mapping, %u "
                "value cases PASS\n",
                cases);
}
