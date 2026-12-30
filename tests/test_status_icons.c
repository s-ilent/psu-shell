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
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define ICON_QUEUE_SCOPE 1
#include "../core/ui_scale.h"
#include "geometry.inc"
typedef struct
{
    OwnerTransform t;
    u32 queue, buffer, start, epoch, status_variant;
} IconBatch;
#include "sidecar.inc"
static u32 checks;
static void ck(int b)
{
    HOST_CHECK(b);
    checks++;
}
static u32 bits(float f)
{
    u32 v;
    memcpy(&v, &f, 4);
    return v;
}
static float flt(u32 v)
{
    float f;
    memcpy(&f, &v, 4);
    return f;
}
static void near(float a, float b)
{
    ck(fabsf(a - b) < .01f);
}
static u32 records[255][12], before[255][12], out[12];
static void fill(u32 slot, u32 id, float x, float y, int clip)
{
    u32* r = records[slot];
    memset(r, 0, 48);
    r[0] = id;
    r[1] = 0xffaabbcc;
    r[2] = bits(x);
    r[3] = bits(y);
    r[4] = r[5] = bits(1);
    r[6] = clip ? bits(x - 5) : 0;
    r[7] = clip ? bits(y - 5) : 0;
    r[8] = r[9] = bits(clip ? 128 : 9999);
    r[10] = bits(-10);
    r[11] = 0x12345678;
}
int main(void)
{
    const u32 dims[][2] = {{1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}, {7680, 4320},
                           {1280, 800}, {1920, 1200}, {2560, 1080}, {3440, 1440},
                           {5120, 1440}, {7680, 720}, {1280, 1280}, {3840, 2161}, {1366, 768}};
    for (unsigned d = 0; d < COUNT(dims); d++)
        for (unsigned p = 50; p <= 100; p++)
            for (unsigned clip = 0; clip < 2; clip++)
                for (u32 start = 0; start < 255; start++)
                {
                    u32 w = dims[d][0], h = dims[d][1], count = start + 15 < 255 ? start + 15 : 255;
                    OwnerTransform t;
                    IconBatch batch;
                    ui_scale_percent = p;
                    float rx = (w - 1280) * .075f, ry = (h - 720) * .075f;
                    float dx = psu_uniform_fit_display(w, h) ? w * .075f : rx;
                    float dy = psu_uniform_fit_display(w, h) ? h * .075f : ry;
                    ck(make_owner_transform(&t, 30, w, h, dx, dy));
                    clear_icon_tags();
                    if (start)
                        fill(start - 1, 89, rx + 100, ry + 100, clip);
                    for (u32 i = start; i < count; i++)
                        fill(i, 89, rx + 100 + 14 * (i - start), ry + 120, clip);
                    if (count < 255)
                        fill(count, 233, rx + 100, ry + 120, clip);
                    memcpy(before, records, sizeof records);
                    begin_icon_batch(&batch, 1, 2, start, &t, w, h);
                    ck(batch.t.kind == 30);
                    ck(end_icon_batch(&batch, 1, 2, count + (count < 255), &records[0][0], w, h) == count - start);
                    if (start)
                    {
                        ck(!consume_icon(1, 2, count, start - 1, records[start - 1], out, w, h));
                        ck(!take_low_icon_owned());
                    }
                    for (u32 i = start; i < count; i++)
                    {
                        ck(consume_icon(1, 2, count, i, records[i], out, w, h));
                        ck(take_low_icon_owned());
                        near(flt(out[2]), ui_display_axis_map(flt(records[i][2]), dx, w, h, 1280));
                        near(flt(out[3]), ui_display_axis_map(flt(records[i][3]), dy, w, h, 720));
                        near(flt(out[4]), ui_display_axis_scale(w, h, 1280));
                        near(flt(out[5]), ui_display_axis_scale(w, h, 720));
                        ck(out[0] == 89 && out[1] == records[i][1] && out[10] == records[i][10] &&
                           out[11] == records[i][11]);
                        if (!clip)
                            ck(!memcmp(out + 6, records[i] + 6, 16));
                        else
                        {
                            near(flt(out[6]), ui_display_axis_map(flt(records[i][6]), dx, w, h, 1280));
                            near(flt(out[7]), ui_display_axis_map(flt(records[i][7]), dy, w, h, 720));
                            near(flt(out[8]), 128 * ui_display_axis_scale(w, h, 1280));
                            near(flt(out[9]), 128 * ui_display_axis_scale(w, h, 720));
                        }
                        ck(!consume_icon(1, 2, count, i, records[i], out, w, h));
                        ck(!take_low_icon_owned());
                    }
                    if (count < 255)
                    {
                        ck(!consume_icon(1, 2, count + 1, count, records[count], out, w, h));
                        ck(!take_low_icon_owned());
                    }
                    ck(!memcmp(before, records, sizeof records));
                }
    OwnerTransform t;
    IconBatch b;
    ui_scale_percent = 75;
    ck(make_owner_transform(&t, 30, 3840, 2160, 192, 108));
    fill(0, 89, 300, 300, 0);
    clear_icon_tags();
    begin_icon_batch(&b, 1, 2, 0, &t, 3840, 2160);
    ck(end_icon_batch(&b, 1, 2, 1, &records[0][0], 3840, 2160) == 1);
    ck(!consume_icon(1, 2, 1, 0, records[0], out, 1920, 1080) && take_low_icon_owned());
    begin_icon_batch(&b, 1, 2, 0, &t, 3840, 2160);
    ck(end_icon_batch(&b, 1, 2, 1, &records[0][0], 3840, 2160) == 1);
    records[0][1]++;
    ck(!consume_icon(1, 2, 1, 0, records[0], out, 3840, 2160) && !take_low_icon_owned());
    records[0][1]--;
    begin_icon_batch(&b, 1, 2, 0, &t, 3840, 2160);
    clear_icon_tags();
    ck(!end_icon_batch(&b, 1, 2, 1, &records[0][0], 3840, 2160));
    begin_icon_batch(&b, 1, 2, 255, &t, 3840, 2160);
    ck(!b.t.kind);
    /* Exhaust the low atlas plus boundary/high-atlas IDs. Same-ID records
       outside the status append interval must retain their native ownership. */
    const u32 allowed[] = {29,  30,  31,  50,  51,  89,  94,  105, 106, 107, 108, 109, 110, 111, 112, 113, 114,
                           115, 116, 117, 118, 119, 122, 123, 151, 301, 302, 363, 364, 365, 366, 367, 368, 369};
    for (u32 id = 0; id <= 1200; id++)
    {
        int known = 0;
        for (u32 k = 0; k < COUNT(allowed); k++)
            if (id == allowed[k])
                known = 1;
        ck(status_icon_id(id) == known);
        for (u32 clip = 0; clip < 2; clip++)
        {
            clear_icon_tags();
            fill(0, id, 300, 300, clip);
            fill(1, id, 300, 300, clip);
            fill(2, id, 300, 300, clip);
            memcpy(before, records, sizeof records);
            begin_icon_batch(&b, 1, 2, 1, &t, 3840, 2160);
            ck(end_icon_batch(&b, 1, 2, 2, &records[0][0], 3840, 2160) == (u32)known);
            ck(!consume_icon(1, 2, 3, 0, records[0], out, 3840, 2160) && !take_low_icon_owned());
            ck(consume_icon(1, 2, 3, 1, records[1], out, 3840, 2160) == known);
            ck(take_low_icon_owned() == known);
            if (known)
            {
                near(flt(out[2]), ui_axis_map(300, t.dx, 3840, 1280));
                near(flt(out[3]), ui_axis_map(300, t.dy, 2160, 720));
                ck(out[0] == id && out[1] == records[1][1] && out[10] == records[1][10] && out[11] == records[1][11]);
                if (!clip)
                    ck(!memcmp(out + 6, records[1] + 6, 16));
            }
            ck(!consume_icon(1, 2, 3, 2, records[2], out, 3840, 2160) && !take_low_icon_owned());
            ck(!memcmp(before, records, sizeof records));
        }
    }
    /* The ability method's two enqueue sites have a separate ID domain.
       Keep the rating-strip allowlist unchanged, even for a reused batch. */
    for (u32 id = 0; id <= 2001; ++id)
    {
        int known = id == 52 || (id >= 152 && id <= 407);
        ck(ability_status_icon_id(id) == known);
        for (u32 clip = 0; clip < 2; ++clip)
        {
            clear_icon_tags();
            fill(0, id, 300, 300, clip);
            fill(1, id, 300, 300, clip);
            fill(2, id, 300, 300, clip);
            memcpy(before, records, sizeof records);
            begin_icon_batch(&b, 1, 2, 1, &t, 3840, 2160);
            ck(!b.status_variant);
            b.status_variant = 1;
            ck(end_icon_batch(&b, 1, 2, 2, &records[0][0], 3840, 2160) == (u32)known);
            ck(!consume_icon(1, 2, 3, 0, records[0], out, 3840, 2160) && !take_low_icon_owned());
            ck(consume_icon(1, 2, 3, 1, records[1], out, 3840, 2160) == known);
            ck(take_low_icon_owned() == known);
            if (known)
            {
                near(flt(out[2]), ui_axis_map(300, t.dx, 3840, 1280));
                near(flt(out[3]), ui_axis_map(300, t.dy, 2160, 720));
                ck(out[0] == id && out[1] == records[1][1] && out[10] == records[1][10]);
                if (!clip)
                    ck(!memcmp(out + 6, records[1] + 6, 16));
            }
            ck(!consume_icon(1, 2, 3, 2, records[2], out, 3840, 2160) && !take_low_icon_owned());
            ck(!memcmp(before, records, sizeof records));
            begin_icon_batch(&b, 1, 2, 1, &t, 3840, 2160);
            ck(!b.status_variant);
            ck(end_icon_batch(&b, 1, 2, 2, &records[0][0], 3840, 2160) == (u32)status_icon_id(id));
        }
    }
    /* Job low/high atlas ownership, all IDs, both clips and batch reuse. */
    for (u32 id = 0; id <= 2001; ++id)
    {
        int low = id <= 24 || id == 371 || id == 372;
        int high = id >= 1095 && id <= 1099;
        ck(job_status_icon_id(id) == low);
        for (u32 clip = 0; clip < 2; ++clip)
        {
            clear_icon_tags();
            fill(0, id, 300, 300, clip);
            fill(1, id, 300, 300, clip);
            fill(2, id, 300, 300, clip);
            memcpy(before, records, sizeof records);
            begin_icon_batch(&b, 1, 2, 1, &t, 3840, 2160);
            ck(!b.status_variant);
            b.status_variant = 2;
            ck(end_icon_batch(&b, 1, 2, 2, &records[0][0], 3840, 2160) == (u32)low);
            ck(consume_icon(1, 2, 3, 1, records[1], out, 3840, 2160) == low);
            ck(take_low_icon_owned() == low);
            if (low)
            {
                near(flt(out[2]), ui_axis_map(300, t.dx, 3840, 1280));
                near(flt(out[3]), ui_axis_map(300, t.dy, 2160, 720));
                if (!clip)
                    ck(!memcmp(out + 6, records[1] + 6, 16));
            }
            ck(!memcmp(before, records, sizeof records));
            ck(map_job_high_icon(records[1], &t, 3840, 2160) == high);
            if (high)
            {
                near(flt(records[1][2]), ui_axis_map(300, t.dx, 3840, 1280));
                near(flt(records[1][3]), ui_axis_map(300, t.dy, 2160, 720));
                if (!clip)
                    ck(!memcmp(records[1] + 6, before[1] + 6, 16));
            }
            else
                ck(!memcmp(before[1], records[1], 48));
            ck(!memcmp(before[0], records[0], 48) && !memcmp(before[2], records[2], 48));
            begin_icon_batch(&b, 1, 2, 1, &t, 3840, 2160);
            ck(!b.status_variant);
            ck(end_icon_batch(&b, 1, 2, 2, &records[0][0], 3840, 2160) == (u32)status_icon_id(id));
        }
    }
    printf("PASS: %u status icon ownership, pitch, scale, clipping and queue checks\n", checks);
}
