#include "../settings/display_preview.h"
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

int main()
{
    using namespace psuset;
    unsigned cases = 0;
    for (unsigned w : {640u, 1280u, 1920u, 2560u, 3440u, 3840u, 5120u, 7680u})
        for (unsigned h : {480u, 720u, 960u, 1024u, 1080u, 1440u, 2160u, 4320u})
            for (unsigned scale = 50; scale <= 100; ++scale)
            {
                const auto p = fit_preview(w,h,480,180);
                HOST_CHECK(p.width <= 480.001f && p.height <= 180.001f);
                HOST_CHECK(std::abs(p.width/p.height - float(w)/h) < .0001f);
                const auto neutral = preview_hud_scale(w,h,100,false);
                HOST_CHECK(preview_hud_scale(w,h,scale,false) == neutral);
                const auto active = preview_scale_active(w,h,true);
                HOST_CHECK(std::abs(preview_hud_scale(w,h,scale,true) - neutral*(active ? scale/100.f : 1.f)) < .0001f);
                ++cases;
            }
    HOST_CHECK(fit_preview(0,1080,100,100).width == 0);
    HOST_CHECK(example_vertical_fov(75) == 45 && example_vertical_fov(100) == 60 && example_vertical_fov(150) == 90);
    const std::vector<unsigned> rates{60,90,120,144,165,180,240};
    HOST_CHECK(!suggest_rate(0,rates) && !suggest_rate(50,rates));
    HOST_CHECK(suggest_rate(120,rates)->fps == 120 && suggest_rate(120,rates)->divisor);
    HOST_CHECK(suggest_rate(360,rates)->fps == 180 && suggest_rate(360,rates)->divisor);
    HOST_CHECK(suggest_rate(75,rates)->fps == 60 && !suggest_rate(75,rates)->divisor);
    HOST_CHECK(suggest_rate(144,rates)->fps == 144);
    HOST_CHECK(!suggest_rate(120,{}));
    for (unsigned hz=1; hz<=1000; ++hz)
        if (auto r=suggest_rate(hz,rates))
        {
            HOST_CHECK(r->fps<=hz && std::find(rates.begin(),rates.end(),r->fps)!=rates.end());
            HOST_CHECK(r->divisor == (hz%r->fps==0));
            ++cases;
        }
    std::printf("Display preview: %u geometry/rate cases PASS\n",cases);
}
