#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <math.h>
#include <stdio.h>
#include <stdint.h>
typedef uint32_t u32;
#define __fastcall
#define __cdecl
static u32 width, height;
#define PSU_SCREEN_WIDTH (&width)
#define PSU_SCREEN_HEIGHT (&height)
static void mock_render(u32, void*, const float*, float, float);
static void mock_a(const float*, void*, u32, float, float, float);
static void mock_b(const float*, void*, u32, float);
static void mock_c(const float*, void*, u32, float, float, float);
static float* mock_vec(float* out, const float* in, float k)
{
    out[0] = in[0] * k;
    out[1] = in[1] * k;
    return out;
}
#define PSU_NUMBER_RENDER mock_render
#define PSU_NUMBER_VEC_SCALE mock_vec
#define PSU_NUMBER_RISE_A mock_a
#define PSU_NUMBER_RISE_B mock_b
#define PSU_NUMBER_RISE_C mock_c
#include "../core/ui_scale.h"
#include "policy.inc"
#include "adapters.inc"
static unsigned checks, calls, variant;
static float original[2], native_time, native_scale, expected_factor;
static float begin_time = 0.25f, end_time = 1.75f;
static int owner, other;
static u32 value = 1234;
static void ck(int x)
{
    HOST_CHECK(x);
    checks++;
}
static void near(float a, float b)
{
    ck(fabsf(a - b) < .004f);
}
static const float* native_pointer;
static int foreign;
static void mock_render(u32 v, void* obj, const float* pos, float alpha, float scale)
{
    calls++;
    ck(v == value);
    ck(obj == (foreign ? &other : &owner));
    ck(alpha == .625f);
    ck(combat_number_active_factor == expected_factor);
    if (isnan(native_scale))
        ck(isnan(scale));
    else
        ck(scale == native_scale * expected_factor);
    ck(pos[0] == original[0]);
    float y = original[1] - 30 * native_time;
    near(pos[1], foreign ? y : original[1] + (y - original[1]) * expected_factor);
    ck((pos == native_pointer) == (foreign || expected_factor == 1));
    float in[] = {40, 20}, out[2];
    ck(hook_combat_number_half(out, in, .5f) == out);
    near(out[0], 20 * expected_factor);
    near(out[1], 10 * expected_factor);
}
static void call_native(const float* pos, void* obj, u32 v, float t, unsigned which)
{
    ck(which == variant && pos == original && obj == &owner && v == value && t == native_time);
    float adjusted[] = {pos[0], pos[1] - 30 * t};
    native_pointer = adjusted;
    hook_combat_number(v, foreign ? &other : obj, adjusted, .625f, native_scale);
    ck(adjusted[1] == pos[1] - 30 * t);
    ck(number_rise_scope.valid && number_rise_scope.obj == obj);
}
static void mock_a(const float* pos, void* obj, u32 v, float t, float begin, float end)
{
    ck(begin == begin_time && end == end_time);
    call_native(pos, obj, v, t, 0);
}
static void mock_b(const float* pos, void* obj, u32 v, float t)
{
    call_native(pos, obj, v, t, 1);
}
static void mock_c(const float* pos, void* obj, u32 v, float t, float begin, float end)
{
    ck(begin == begin_time && end == end_time);
    call_native(pos, obj, v, t, 2);
}
int main(void)
{
    const u32 sizes[][2] = {{1280, 720},  {1600, 900},  {1920, 1080}, {2560, 1440}, {3840, 2160},
                            {7680, 4320}, {1920, 1200}, {3440, 1440}, {0, 0}};
    const float phases[] = {0, .125f, .5f, 1, 1.75f, 3};
    const float sizes_native[] = {.125f, .5f, 1, 1.5f, 3, 64, 0, -1, 65, NAN, INFINITY};
    for (unsigned r = 0; r < sizeof sizes / sizeof sizes[0]; r++)
        for (unsigned p = 50; p <= 100; p++)
            for (unsigned t = 0; t < sizeof phases / sizeof phases[0]; t++)
                for (unsigned a = 0; a < sizeof sizes_native / sizeof sizes_native[0]; a++)
                    for (variant = 0; variant < 3; variant++)
                    {
                        width = sizes[r][0];
                        height = sizes[r][1];
                        ui_scale_percent = p;
                        original[0] = width * .5f;
                        original[1] = height * .5f;
                        native_time = phases[t];
                        native_scale = sizes_native[a];
                        expected_factor =
                            r > 0 && r < 8 && native_scale > 0 && native_scale <= 64
                                ? (width / 1280.f < height / 720.f ? width / 1280.f : height / 720.f) * (p / 100.f)
                                : 1;
                        /* Unsupported zero-sized rasters bypass the adjustment. */
                        if (variant == 0)
                            hook_number_rise_a(original, &owner, value, native_time, begin_time, end_time);
                        if (variant == 1)
                            hook_number_rise_b(original, &owner, value, native_time);
                        if (variant == 2)
                            hook_number_rise_c(original, &owner, value, native_time, begin_time, end_time);
                        ck(!number_rise_scope.valid && combat_number_active_factor == 1);
                    }
    width = 3840;
    height = 2160;
    ui_scale_percent = 75;
    original[0] = 1920;
    original[1] = 1080;
    native_time = 1;
    native_scale = 1;
    expected_factor = 2.25f;
    variant = 1;
    foreign = 1;
    hook_number_rise_b(original, &owner, value, native_time);
    foreign = 0;
    NumberRiseScope previous = number_rise_begin(original, &owner, value);
    float other_pos[] = {100, 200}, out[2];
    NumberRiseScope outer = number_rise_begin(other_pos, &other, 999);
    ck(number_rise_scope.obj == &other);
    number_rise_scope = outer;
    ck(number_rise_scope.obj == &owner && number_rise_scope.y == 1080);
    float adjusted[] = {1920, 1050};
    ck(number_rise_position(value + 1, &owner, adjusted, width, height, 2.25f, out) == adjusted);
    ck(number_rise_position(value, &other, adjusted, width, height, 2.25f, out) == adjusted);
    adjusted[0] = NAN;
    ck(number_rise_position(value, &owner, adjusted, width, height, 2.25f, out) == adjusted);
    adjusted[0] = 1920;
    adjusted[1] = INFINITY;
    ck(number_rise_position(value, &owner, adjusted, width, height, 2.25f, out) == adjusted);
    number_rise_scope = previous;
    ck(!number_rise_scope.valid);
    ck(number_rise_position(value, &owner, adjusted, width, height, 2.25f, out) == adjusted);
    printf("PASS: %u combat rise checks, %u native renderer calls\n", checks, calls);
}
