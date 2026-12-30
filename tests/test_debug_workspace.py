"""Developer workspace layout: catalog defaults, grid fit, clamping, strict parse."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess, tempfile
root = _REPO_ROOT
source = r'''
#include "debug_catalog.h"
#include "workspace.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <limits>
#include <string>
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
static bool same_layout(const psu_debug::WorkspaceState& a, const psu_debug::WorkspaceState& b) {
    for (unsigned i = 0; i < psu_debug::WorkspaceState::kMax; ++i) {
        const psu_debug::WorkspaceToolState& x = a.tools[i];
        const psu_debug::WorkspaceToolState& y = b.tools[i];
        if (x.visible != y.visible || x.applied != y.applied || x.collapsed != y.collapsed ||
            x.x != y.x || x.y != y.y || x.w != y.w || x.h != y.h) return false;
    }
    return true;
}
static bool same_state(const psu_debug::WorkspaceState& a, const psu_debug::WorkspaceState& b) {
    return same_layout(a, b) && a.initialized == b.initialized && a.dirty == b.dirty;
}
static bool well_formed(const psu_debug::WorkspaceToolState& t, float width, float height) {
    return std::isfinite(t.x) && std::isfinite(t.y) && std::isfinite(t.w) && std::isfinite(t.h) &&
           t.w > 0.f && t.h > 0.f && t.x >= 0.f && t.y >= 0.f &&
           t.x + t.w <= width + 1e-2f && t.y + t.h <= height + 1e-2f;
}
int main() {
    using namespace psu_debug;
    const DebugCatalog& c = default_catalog();
    const float NaN = std::numeric_limits<float>::quiet_NaN();
    const float Inf = std::numeric_limits<float>::infinity();
    /* Catalog metadata and counts include the Appearance tool. */
    HOST_CHECK(c.window_count() == 6);
    HOST_CHECK(c.section_count() == 26);
    HOST_CHECK(c.field_count() == 389);
    struct ExpectedWindow { const char* id; const char* category; bool default_open; };
    const ExpectedWindow expected[] = {
        {"engine", "System", true}, {"world", "System", false}, {"graphics", "Graphics", true},
        {"pacing", "Game", false}, {"gameplay", "UI", false}, {"appearance", "Tools", false}};
    for (unsigned i = 0; i < 6; ++i) {
        const WindowDef* w = c.window_at(i);
        HOST_CHECK(w && w->id && w->category && w->title);
        HOST_CHECK(std::strcmp(w->id, expected[i].id) == 0);
        HOST_CHECK(std::strcmp(w->category, expected[i].category) == 0);
        HOST_CHECK(w->default_open == expected[i].default_open);
    }
    /* Reset defaults, grid fit, visibility/size/position on standard displays. */
    struct Resolution { float width, height, scale; };
    const Resolution resolutions[] = {
        {1280.f, 720.f, 1.f}, {1920.f, 1080.f, 1.f}, {2560.f, 1440.f, 1.f}, {3840.f, 2160.f, 1.f},
        {1280.f, 720.f, 1.5f}, {1920.f, 1080.f, 2.f}, {2560.f, 1440.f, 2.f}, {3840.f, 2160.f, 2.f}};
    for (const Resolution& r : resolutions) {
        WorkspaceState ws;
        ws.tools[0].visible = false; ws.tools[1].visible = true; ws.tools[2].collapsed = true;
        ws.tools[0].x = 9999.f; ws.tools[0].w = -1.f; ws.dirty = false;
        workspace_reset_layout(ws, c, r.width, r.height, r.scale);
        HOST_CHECK(ws.initialized && ws.dirty);
        for (unsigned i = 0; i < 6; ++i) {
            const WorkspaceToolState& t = ws.tools[i];
            HOST_CHECK(t.visible == expected[i].default_open);
            HOST_CHECK(!t.applied && !t.collapsed);
            HOST_CHECK(well_formed(t, r.width, r.height));
            HOST_CHECK(t.w >= 1.f && t.h >= 1.f);
        }
        for (unsigned i = 0; i < 6; ++i) for (unsigned j = i + 1; j < 6; ++j) {
            const WorkspaceToolState& a = ws.tools[i];
            const WorkspaceToolState& b = ws.tools[j];
            const bool overlap = a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
            HOST_CHECK(!overlap);
        }
    }
    /* Invalid reset dimensions fall back to 1280x720 at scale 1. */
    {
        WorkspaceState reference, fallback;
        workspace_reset_layout(reference, c, 1280.f, 720.f, 1.f);
        workspace_reset_layout(fallback, c, NaN, -5.f, 0.f);
        HOST_CHECK(same_layout(reference, fallback));
        workspace_reset_layout(fallback, c, 0.f, Inf, -1.f);
        HOST_CHECK(same_layout(reference, fallback));
    }
    /* Reset on tiny screens still leaves every default window on-screen. */
    const Resolution tiny_resolutions[] = {
        {1.f, 1.f, 1.f}, {10.f, 10.f, 1.f}, {64.f, 48.f, 1.f}, {320.f, 240.f, 1.f}, {200.f, 80.f, 2.f}};
    for (const Resolution& r : tiny_resolutions) {
        WorkspaceState ws;
        workspace_reset_layout(ws, c, r.width, r.height, r.scale);
        HOST_CHECK(ws.initialized && ws.dirty);
        for (unsigned i = 0; i < 6; ++i) HOST_CHECK(well_formed(ws.tools[i], r.width, r.height));
    }
    /* Clamp repairs non-finite, zero, negative, oversized and off-screen state. */
    {
        WorkspaceState ws;
        workspace_reset_layout(ws, c, 1280.f, 720.f, 1.f);
        WorkspaceToolState& t = ws.tools[0];
        t.x = NaN; t.y = NaN; t.w = NaN; t.h = NaN; t.collapsed = true;
        workspace_clamp(ws, 0, 1280.f, 720.f, 1.f);
        HOST_CHECK(well_formed(t, 1280.f, 720.f));
        HOST_CHECK(t.w >= 260.f && t.h >= 140.f && t.collapsed);
        t.x = -50.f; t.y = 10000.f; t.w = 0.f; t.h = -5.f;
        workspace_clamp(ws, 0, 1280.f, 720.f, 1.f);
        HOST_CHECK(well_formed(t, 1280.f, 720.f));
        HOST_CHECK(t.w >= 260.f && t.h >= 140.f);
        t.x = 99999.f; t.y = 99999.f; t.w = 99999.f; t.h = 99999.f;
        workspace_clamp(ws, 0, 1280.f, 720.f, 1.f);
        HOST_CHECK(well_formed(t, 1280.f, 720.f));
        t.x = -100.f; t.y = -100.f; t.w = 300.f; t.h = 200.f;
        workspace_clamp(ws, 0, 1280.f, 720.f, 1.f);
        HOST_CHECK(well_formed(t, 1280.f, 720.f));
        /* Non-finite scale falls back to 1. */
        t = WorkspaceToolState{};
        workspace_clamp(ws, 0, 1280.f, 720.f, NaN);
        HOST_CHECK(well_formed(t, 1280.f, 720.f) && t.w >= 260.f && t.h >= 140.f);
        /* Tiny viewports keep positive finite geometry inside the screen. */
        const Resolution clamp_resolutions[] = {
            {1.f, 1.f, 1.f}, {5.f, 5.f, 1.f}, {32.f, 24.f, 1.f}, {250.f, 100.f, 1.f}, {640.f, 360.f, 2.f}};
        for (const Resolution& r : clamp_resolutions) {
            t = WorkspaceToolState{};
            t.x = -1e6f; t.y = -1e6f; t.w = 1e6f; t.h = 1e6f;
            workspace_clamp(ws, 0, r.width, r.height, r.scale);
            HOST_CHECK(well_formed(t, r.width, r.height));
            t.x = NaN; t.y = Inf; t.w = -1.f; t.h = NaN;
            workspace_clamp(ws, 0, r.width, r.height, r.scale);
            HOST_CHECK(well_formed(t, r.width, r.height));
        }
        /* Invalid screen dimensions still repair the fields themselves. */
        t.x = NaN; t.y = Inf; t.w = NaN; t.h = 0.f;
        workspace_clamp(ws, 0, NaN, 0.f, 1.f);
        HOST_CHECK(std::isfinite(t.x) && std::isfinite(t.y) && std::isfinite(t.w) && std::isfinite(t.h));
        HOST_CHECK(t.w > 0.f && t.h > 0.f);
        /* Out-of-range indices are ignored. */
        WorkspaceState before = ws;
        workspace_clamp(ws, WorkspaceState::kMax, 1280.f, 720.f, 1.f);
        workspace_clamp(ws, 9999u, 1280.f, 720.f, 1.f);
        HOST_CHECK(same_state(ws, before));
    }
    /* Format/parse exact round-trip, including modified presentation state. */
    WorkspaceState ws;
    workspace_reset_layout(ws, c, 1920.f, 1080.f, 1.f);
    ws.tools[0].visible = false;
    ws.tools[1].visible = true;
    ws.tools[2].collapsed = true;
    ws.tools[3].x = 123.456789f;
    ws.tools[3].y = -0.125f;
    ws.tools[3].w = 300.25f;
    ws.tools[3].h = 210.75f;
    char text[4096];
    const int length = workspace_format(ws, c, text, sizeof(text));
    HOST_CHECK(length > 0 && int(std::strlen(text)) == length);
    HOST_CHECK(std::strncmp(text, "PSU_WORKSPACE_LAYOUT 1\n", 23) == 0);
    for (std::size_t i = 0; i < c.field_count(); ++i)
        HOST_CHECK(std::strstr(text, c.field_at(i)->id) == nullptr);
    {
        WorkspaceState defaults, loaded;
        workspace_reset_layout(defaults, c, 1280.f, 720.f, 1.f);
        loaded.tools[1].visible = true;
        loaded.dirty = true;
        HOST_CHECK(workspace_parse(defaults, loaded, c, text));
        HOST_CHECK(same_layout(loaded, ws));
        HOST_CHECK(loaded.initialized && !loaded.dirty);
        for (unsigned i = 0; i < WorkspaceState::kMax; ++i) HOST_CHECK(!loaded.tools[i].applied);
        char text2[4096];
        const int length2 = workspace_format(loaded, c, text2, sizeof(text2));
        HOST_CHECK(length2 == length && std::strcmp(text2, text) == 0);
    }
    /* Format rejects invalid sizes and small buffers. */
    {
        WorkspaceState bad = ws;
        bad.tools[0].w = NaN;
        HOST_CHECK(workspace_format(bad, c, text, sizeof(text)) == 0);
        bad = ws;
        bad.tools[2].h = 0.f;
        HOST_CHECK(workspace_format(bad, c, text, sizeof(text)) == 0);
        bad = ws;
        bad.tools[3].x = Inf;
        HOST_CHECK(workspace_format(bad, c, text, sizeof(text)) == 0);
        char small[8];
        HOST_CHECK(workspace_format(ws, c, small, sizeof(small)) == 0);
        HOST_CHECK(workspace_format(ws, c, nullptr, 0) == 0);
    }
    /* Clamping then persisting stays exact and on-screen. */
    {
        WorkspaceState clamped;
        workspace_reset_layout(clamped, c, 3840.f, 2160.f, 2.f);
        for (unsigned i = 0; i < 6; ++i) {
            clamped.tools[i].x += 500.f * float(i + 1);
            clamped.tools[i].y += 300.f * float(i + 1);
            clamped.tools[i].w += 200.f;
            clamped.tools[i].h = i == 1 ? NaN : clamped.tools[i].h + 100.f;
        }
        for (unsigned i = 0; i < 6; ++i) workspace_clamp(clamped, i, 1024.f, 600.f, 1.f);
        for (unsigned i = 0; i < 6; ++i) HOST_CHECK(well_formed(clamped.tools[i], 1024.f, 600.f));
        char clamped_text[4096];
        const int n = workspace_format(clamped, c, clamped_text, sizeof(clamped_text));
        HOST_CHECK(n > 0);
        WorkspaceState defaults, loaded;
        workspace_reset_layout(defaults, c, 1280.f, 720.f, 1.f);
        HOST_CHECK(workspace_parse(defaults, loaded, c, clamped_text));
        HOST_CHECK(same_layout(loaded, clamped));
        char again[4096];
        HOST_CHECK(workspace_format(loaded, c, again, sizeof(again)) == n &&
                   std::strcmp(again, clamped_text) == 0);
    }
    /* Rejection leaves the target equal to defaults with no partial mutation. */
    auto expect_reject = [&](const char* bad) {
        WorkspaceState defaults, target;
        workspace_reset_layout(defaults, c, 1920.f, 1080.f, 1.f);
        defaults.tools[0].collapsed = true;
        defaults.tools[2].visible = false;
        defaults.dirty = true;
        const WorkspaceState before = defaults;
        workspace_reset_layout(target, c, 1280.f, 720.f, 1.f);
        target.tools[1].visible = true;
        target.dirty = false;
        HOST_CHECK(!workspace_parse(defaults, target, c, bad));
        HOST_CHECK(same_state(target, defaults));
        HOST_CHECK(same_state(defaults, before));
    };
    expect_reject(nullptr);
    expect_reject("");
    expect_reject("\n\n\t\r\n");
    expect_reject("GARBAGE\nPSU_WORKSPACE_LAYOUT 1\n");
    const std::string good_tool = "tool engine visible 1 collapsed 0 x 10 y 20 w 300 h 200\n";
    const std::string valid = "PSU_WORKSPACE_LAYOUT 1\n" + good_tool;
    expect_reject(("PSU_WORKSPACE_LAYOUT 2\n" + good_tool).c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 10\n" + good_tool).c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 01\n" + good_tool).c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 1 extra\n" + good_tool).c_str());
    expect_reject(("psu_workspace_layout 1\n" + good_tool).c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT\n" + good_tool).c_str());
    expect_reject("PSU_WORKSPACE_LAYOUT 1\n");
    expect_reject((valid + "PSU_WORKSPACE_LAYOUT 1\n").c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 1\n" + good_tool + "PSU_WORKSPACE_LAYOUT 2\n").c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 1\n" + good_tool + "tool engine visible 0 collapsed 0 x 1 y 2 w 3 h 4\n").c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 1\n" + good_tool + "tool graphics visible 1 collapsed 0 x 1 y 2 w 0 h 4\n").c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 1\n" + good_tool.substr(0, good_tool.size() - 4)).c_str());
    const char* bad_records[] = {
        "tool engine visible 1 collapsed 0 x nan y 20 w 300 h 200\n",
        "tool engine visible 1 collapsed 0 x 10 y inf w 300 h 200\n",
        "tool engine visible 1 collapsed 0 x 10 y 20 w nan h 200\n",
        "tool engine visible 1 collapsed 0 x 10 y 20 w 300 h inf\n",
        "tool engine visible 1 collapsed 0 x 10 y 20 w 0 h 200\n",
        "tool engine visible 1 collapsed 0 x 10 y 20 w 300 h 0\n",
        "tool engine visible 1 collapsed 0 x 10 y 20 w 300 h -5\n",
        "tool engine visible 2 collapsed 0 x 10 y 20 w 300 h 200\n",
        "tool engine visible 1 collapsed -1 x 10 y 20 w 300 h 200\n",
        "tool engine visible 1 collapsed 0 x 10 y 20 w 300\n",
        "tool engine visible 1 collapsed 0 x abc y 20 w 300 h 200\n",
        "tool engine visible 1 collapsed 0 x 10 y 20 w 300 h 200 junk\n",
        "tool engine visible 1 collapsed 0 x 10 y 20 w 300 h 200 7\n",
        "tool visible 1 collapsed 0 x 10 y 20 w 300 h 200\n",
    };
    for (const char* record : bad_records) expect_reject(("PSU_WORKSPACE_LAYOUT 1\n" + std::string(record)).c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 1\n" + good_tool + good_tool).c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 1\n" + good_tool + "tool graphics visible 1 collapsed 0 x 1 y 2 w 3 h 4\n" +
                   "tool graphics visible 1 collapsed 0 x 1 y 2 w 3 h 4\n")
                      .c_str());
    expect_reject(("PSU_WORKSPACE_LAYOUT 1\n" + std::string(300, 'A')).c_str());
    /* Unknown tool ids and unknown record types are ignored. */
    {
        WorkspaceState defaults, loaded;
        workspace_reset_layout(defaults, c, 1280.f, 720.f, 1.f);
        defaults.tools[0].visible = false;
        const std::string extended = std::string(text) +
            "tool future_tool visible 1 collapsed 1 x 5 y 5 w 100 h 100\n" +
            "future_setting rate 144\n" +
            "settings fov 120\n";
        HOST_CHECK(workspace_parse(defaults, loaded, c, extended.c_str()));
        HOST_CHECK(same_layout(loaded, ws));
        /* A missing known tool keeps its default entry. */
        const std::string single = "PSU_WORKSPACE_LAYOUT 1\n" + good_tool;
        WorkspaceState one;
        HOST_CHECK(workspace_parse(defaults, one, c, single.c_str()));
        HOST_CHECK(one.tools[0].x == 10.f && one.tools[0].y == 20.f && one.tools[0].w == 300.f && one.tools[0].h == 200.f);
        HOST_CHECK(one.tools[0].visible == true && one.tools[0].collapsed == false);
        HOST_CHECK(one.tools[1].visible == defaults.tools[1].visible);
        HOST_CHECK(one.tools[2].visible == defaults.tools[2].visible);
        HOST_CHECK(one.initialized && !one.dirty);
    }
    /* Leading blank lines and CRLF line endings parse identically. */
    {
        WorkspaceState defaults, loaded;
        workspace_reset_layout(defaults, c, 1280.f, 720.f, 1.f);
        std::string crlf = "\n\r\nPSU_WORKSPACE_LAYOUT 1\r\n" + good_tool;
        for (std::size_t p = crlf.find('\n'); p != std::string::npos; p = crlf.find('\n', p + 1))
            if (p == 0 || crlf[p - 1] != '\r') crlf.insert(p, "\r");
        HOST_CHECK(workspace_parse(defaults, loaded, c, crlf.c_str()));
        HOST_CHECK(loaded.tools[0].visible && !loaded.tools[0].collapsed &&
                   loaded.tools[0].x == 10.f && loaded.tools[0].y == 20.f &&
                   loaded.tools[0].w == 300.f && loaded.tools[0].h == 200.f);
    }
    puts("workspace: catalog defaults, 720p/1080p/1440p/4K grid, clamp/repair, strict parse and round-trip PASS");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp) / 'test.cpp'
    p.write_text(source)
    exe = Path(tmp) / 'test'
    subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
                    '-I' + str(root / 'debug'), '-I' + str(root), str(p), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
