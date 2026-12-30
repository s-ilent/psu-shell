"""Contract/catalog/provider host checks with mocked live memory."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import re, subprocess, tempfile
root = _REPO_ROOT
# Engine anchors must agree with the checked-in AOTI-offline profile macros.
profile = (root / 'profiles/aoti_offline.h').read_text()
anchors = (root / 'debug/engine_anchors.h').read_text()
for macro, value in (('PSU_SCREEN_WIDTH', 0x00a6c750), ('PSU_SCREEN_HEIGHT', 0x00a6c754),
                     ('PSU_B_CAMERA_INDEX', 0x00d5cf5c), ('PSU_B_CAMERA_TABLE', 0x00d50f30),
                     ('PSU_B_TICK', 0x009a3824), ('PSU_ICON_QUEUE_PTR', 0x00d5e8b8)):
    m = re.search(r'#define\s+' + macro + r'\s+(0x[0-9a-fA-F]+)', profile)
    assert m and int(m.group(1), 16) == value, (macro, m and m.group(1))
    assert ('0x%08xu' % value) in anchors or ('0x%08xu' % value).replace('0x00', '0x00') in anchors, macro
source = r'''
#include "debug_catalog.h"
#include "safe_memory.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <type_traits>
#include <utility>
#include <vector>
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
struct MockMemory : psu_debug::SafeMemory {
    struct Region { uint32_t base; std::vector<unsigned char> bytes; };
    std::vector<Region> regions;
    Region* find(uint32_t a) {
        for (auto& r : regions) if (a >= r.base && a < r.base + r.bytes.size()) return &r;
        return nullptr;
    }
    psu_debug::MemStatus read_once(uint32_t address, void* out, uint32_t length) override {
        Region* r = find(address);
        if (!r || address - r->base + length > r->bytes.size()) return psu_debug::MemStatus::Unmapped;
        memcpy(out, r->bytes.data() + (address - r->base), length);
        return psu_debug::MemStatus::Ok;
    }
    void write(uint32_t address, const void* src, size_t n) {
        Region* r = find(address);
        if (!r) { regions.push_back({address, std::vector<unsigned char>(n)}); r = &regions.back(); }
        if (address - r->base + n > r->bytes.size()) r->bytes.resize(address - r->base + n);
        memcpy(r->bytes.data() + (address - r->base), src, n);
    }
    void u32(uint32_t a, uint32_t v) { write(a, &v, 4); }
    void f32(uint32_t a, float v) { write(a, &v, 4); }
    void i32(uint32_t a, int32_t v) { write(a, &v, 4); }
    void u8(uint32_t a, uint8_t v) { write(a, &v, 1); }
};
static psu_debug::Value getv(const psu_debug::DebugCatalog& c, const char* id, const psu_debug::Runtime& rt) {
    psu_debug::Value v; HOST_CHECK(psu_debug::get_field(c, id, rt, v) == psu_debug::FieldStatus::Ok); return v;
}
template <class T, class = void> struct HasDebugMode : std::false_type {};
template <class T> struct HasDebugMode<T, std::void_t<decltype(std::declval<T&>().debug_mode)>> : std::true_type {};
template <class T, class = void> struct HasInteractLatched : std::false_type {};
template <class T> struct HasInteractLatched<T, std::void_t<decltype(std::declval<T&>().interact_latched)>> : std::true_type {};
static_assert(HasDebugMode<PsuDebugSnapshot>::value, "PsuDebugSnapshot carries debug_mode");
static_assert(!HasInteractLatched<PsuDebugSnapshot>::value, "PsuDebugSnapshot no longer carries interact_latched");
int main() {
    using namespace psu_debug;
    const DebugCatalog& c = default_catalog();
    HOST_CHECK(PSU_DEBUG_PAGES == 5);
    HOST_CHECK(c.window_count() == 6 && c.section_count() == 26 && c.field_count() == 389);
    /* Window metadata drives workspace visibility, menu category and layout. */
    struct ExpectedWindow { const char* id; const char* title; const char* category; bool default_open; size_t sections; };
    const ExpectedWindow expected_windows[] = {
        {"engine", "PSU Debug - Engine", "System", true, 5},
        {"world", "PSU Debug - World", "System", false, 5},
        {"graphics", "PSU Debug - Graphics", "Graphics", true, 6},
        {"pacing", "PSU Debug - Pacing", "Game", false, 5},
        {"gameplay", "PSU Debug - Gameplay", "UI", false, 4},
        {"appearance", "PSU Debug - Appearance", "Tools", false, 1}};
    HOST_CHECK(sizeof(expected_windows) / sizeof(expected_windows[0]) == c.window_count());
    unsigned default_open_windows = 0;
    for (size_t w = 0; w < c.window_count(); ++w) {
        const WindowDef* win = c.window_at(w);
        const ExpectedWindow& want = expected_windows[w];
        HOST_CHECK(win && win->id && win->title && win->category && *win->category);
        HOST_CHECK(strcmp(win->id, want.id) == 0 && strcmp(win->title, want.title) == 0 &&
                   strcmp(win->category, want.category) == 0);
        HOST_CHECK(win->default_open == want.default_open);
        if (win->default_open) default_open_windows++;
        size_t sections = 0;
        for (size_t s = 0; s < c.section_count(); ++s) {
            const SectionDef* sec = c.section_at(s);
            if (strcmp(sec->window, win->id)) continue;
            sections++;
            size_t fields = 0;
            for (size_t f = 0; f < c.field_count(); ++f) {
                const FieldDef* fd = c.field_at(f);
                if (!strcmp(fd->window, win->id) && !strcmp(fd->section, sec->id)) fields++;
            }
            HOST_CHECK(fields > 0);
        }
        HOST_CHECK(sections == want.sections);
    }
    HOST_CHECK(default_open_windows == 2);
    /* Debug mode bits replace the old latched visibility flag and keep the
       fixed-width snapshot layout used by the ImGui and socket frontends. */
    if(sizeof(void*)==4) {
        HOST_CHECK(sizeof(PsuDebugSnapshot) == 1208 && offsetof(PsuDebugSnapshot, executable) == 1196 &&
                   offsetof(PsuDebugSnapshot, debug_mode) == 1200);
    }
    HOST_CHECK(offsetof(PsuDebugSnapshot,fov_percent)==offsetof(PsuDebugSnapshot,graphics)+sizeof(PsuGraphicsLive));
    HOST_CHECK(offsetof(PsuDebugSnapshot,debug_mode)==offsetof(PsuDebugSnapshot,executable)+sizeof(unsigned));
    HOST_CHECK(PSU_DEBUG_MODE_WORKSPACE == 1 && PSU_DEBUG_MODE_HUD == 2);
    for (size_t i = 0; i < c.field_count(); ++i) {
        const FieldDef* f = c.field_at(i);
        HOST_CHECK(f->id && *f->id && f->label && f->read);
        for (size_t j = i + 1; j < c.field_count(); ++j) HOST_CHECK(strcmp(f->id, c.field_at(j)->id) != 0);
    }
    HOST_CHECK(c.find("engine.display.width") && c.find("world.csd.canvas.0") && c.find("graphics.rendering.msaa") &&
               c.find("pacing.framerate.rate") && c.find("gameplay.uiscale.percent"));
    /* Synthetic provider proves the shared renderer/write interface is generic. */
    {
        DebugCatalog custom;
        HOST_CHECK(custom.add_window("w", "Window"));
        HOST_CHECK(!custom.add_window("w", "Dup"));
        HOST_CHECK(custom.add_section("w", "s", "Section"));
        HOST_CHECK(!custom.add_section("w", "s", "Dup"));
        HOST_CHECK(!custom.add_section("missing", "s2", "No"));
        FieldDef f; f.id = "custom.flag"; f.label = "Flag"; f.window = "w"; f.section = "s"; f.kind = Kind::Bool;
        f.read = [](const Runtime&, uintptr_t, Value& v) { v = Value::of(true); return true; };
        f.write = [](Runtime& r, uintptr_t, const Value& v) { r.command->mask = PSU_TEST_CAMERA; r.command->camera = v.b; return true; };
        HOST_CHECK(custom.add(f));
        HOST_CHECK(!custom.add(f)); /* duplicate id */
        Snapshot:;
        PsuDebugSnapshot snap{}; PsuDebugCommand cmd{};
        Runtime rt; rt.snapshot = &snap; rt.command = &cmd; rt.writable = true;
        Value v;
        HOST_CHECK(get_field(custom, "custom.flag", rt, v) == FieldStatus::Ok && v.kind == Kind::Bool && v.b);
        HOST_CHECK(set_field(custom, "custom.flag", Value::of(false), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_CAMERA && cmd.camera == 0);
        HOST_CHECK(set_field(custom, "missing", Value::of(true), rt) == FieldStatus::Unknown);
        rt.writable = false;
        HOST_CHECK(set_field(custom, "custom.flag", Value::of(true), rt) == FieldStatus::Unavailable);
    }
    /* Snapshot-driven options and live readback. */
    PsuDebugSnapshot s{}; s.executable = EXEC_AOTI_OFFLINE;
    s.live_available = PSU_TEST_RATE | PSU_TEST_CAMERA | PSU_TEST_LOD | PSU_TEST_AF | PSU_TEST_B_ACTION |
                       PSU_TEST_GRAPHICS | PSU_TEST_UI_SCALE | PSU_TEST_FOV | PSU_TEST_GALLERY;
    s.live_rate = 120; s.live_camera = 1; s.live_lod = 1; s.live_af = 1; s.ui_scale_percent = 100; s.fov_percent = 100;
    s.graphics.available = (1u << GL_COUNT) - 1; s.graphics.value[GL_MSAA] = 4; s.graphics.value[GL_BLOOM] = 0;
    s.graphics.value[GL_BLOOM_STRENGTH] = 50; s.highfps.flags = B_OPT_CAMERA;
    s.gallery_status = 2; s.gallery_pending = 0;
    PsuDebugCommand cmd{}; MockMemory mem;
    Runtime rt; rt.snapshot = &s; rt.command = &cmd; rt.memory = &mem; rt.executable = EXEC_AOTI_OFFLINE; rt.writable = true;
    Value v;
    /* Appearance preferences: defaults reproduce the previous workspace;
       live writes update the shared preference state and reject out-of-range
       values through the contract. */
    psu_prefs::reset_appearance();
    HOST_CHECK(get_field(c, "appearance.background_opacity", rt, v) == FieldStatus::Ok && v.u == 94);
    HOST_CHECK(get_field(c, "appearance.font_size", rt, v) == FieldStatus::Ok && v.u == 14);
    HOST_CHECK(get_field(c, "appearance.ui_scale", rt, v) == FieldStatus::Ok && v.u == 100);
    cmd = {};
    HOST_CHECK(set_field(c, "appearance.background_opacity", Value::of(70u), rt) == FieldStatus::Ok &&
               psu_prefs::current_appearance().background_opacity == 70 && cmd.mask == 0);
    HOST_CHECK(set_field(c, "appearance.font_size", Value::of(18u), rt) == FieldStatus::Ok &&
               psu_prefs::current_appearance().font_size == 18);
    HOST_CHECK(set_field(c, "appearance.ui_scale", Value::of(125u), rt) == FieldStatus::Ok &&
               psu_prefs::current_appearance().ui_scale == 125);
    HOST_CHECK(set_field(c, "appearance.background_opacity", Value::of(39u), rt) == FieldStatus::Invalid);
    HOST_CHECK(set_field(c, "appearance.font_size", Value::of(25u), rt) == FieldStatus::Invalid);
    HOST_CHECK(set_field(c, "appearance.ui_scale", Value::of(151u), rt) == FieldStatus::Invalid);
    HOST_CHECK(psu_prefs::clamp_appearance({1, 99, 999}).background_opacity == 40 &&
               psu_prefs::clamp_appearance({1, 99, 999}).font_size == 24 &&
               psu_prefs::clamp_appearance({1, 99, 999}).ui_scale == 150);
    psu_prefs::reset_appearance();
    HOST_CHECK(get_field(c, "pacing.framerate.rate", rt, v) == FieldStatus::Ok && v.u == 120);
    HOST_CHECK(set_field(c, "pacing.framerate.rate", Value::of(144u), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_RATE && cmd.rate == 144);
    HOST_CHECK(set_field(c, "pacing.framerate.rate", Value::of(100u), rt) == FieldStatus::Invalid);
    cmd = {}; HOST_CHECK(set_field(c, "pacing.motion.camera_smoothing", Value::of(false), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_CAMERA && cmd.camera == 0);
    cmd = {}; HOST_CHECK(set_field(c, "pacing.motion.lod_smoothing", Value::of(false), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_LOD && cmd.lod == 0);
    cmd = {}; HOST_CHECK(set_field(c, "pacing.experiments.model", Value::of(true), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_B_ACTION && cmd.b_action == B_CTL_MODEL);
    cmd = {}; HOST_CHECK(set_field(c, "pacing.experiments.reset_counts", Value::of(true), rt) == FieldStatus::Ok && cmd.b_action == B_CTL_RESET);
    cmd = {}; HOST_CHECK(set_field(c, "graphics.rendering.msaa", Value::of(2u), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_GRAPHICS && cmd.graphics_action == GL_MSAA && cmd.graphics_value == 2);
    HOST_CHECK(set_field(c, "graphics.rendering.msaa", Value::of(3u), rt) == FieldStatus::Invalid);
    cmd = {}; HOST_CHECK(set_field(c, "graphics.effects.bloom", Value::of(true), rt) == FieldStatus::Ok && cmd.graphics_action == GL_BLOOM && cmd.graphics_value == 1);
    cmd = {}; HOST_CHECK(set_field(c, "graphics.tuning.glow_gain", Value::of(250u), rt) == FieldStatus::Ok && cmd.graphics_action == GL_GLOW_GAIN && cmd.graphics_value == 250);
    cmd = {}; HOST_CHECK(set_field(c, "graphics.tuning.glare_shape", Value::of(101u), rt) == FieldStatus::Invalid);
    cmd = {}; HOST_CHECK(set_field(c, "graphics.tuning.bloom_spread", Value::of(10u), rt) == FieldStatus::Invalid);
    cmd = {}; HOST_CHECK(set_field(c, "graphics.tuning.bloom_spread", Value::of(150u), rt) == FieldStatus::Ok && cmd.graphics_value == 150);
    cmd = {}; HOST_CHECK(set_field(c, "graphics.filtering.af", Value::of(false), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_AF && cmd.af == 0);
    cmd = {}; HOST_CHECK(set_field(c, "gameplay.uiscale.percent", Value::of(75u), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_UI_SCALE && cmd.ui_scale == 75);
    cmd = {}; HOST_CHECK(set_field(c, "gameplay.uiscale.reset", Value::of(true), rt) == FieldStatus::Ok && cmd.ui_scale == 100);
    cmd = {}; HOST_CHECK(set_field(c, "gameplay.scenecamera.fov", Value::of(125u), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_FOV && cmd.fov_percent == 125);
    cmd = {}; HOST_CHECK(set_field(c, "gameplay.gallery.lower", Value::of(true), rt) == FieldStatus::Ok && cmd.mask == PSU_TEST_GALLERY && cmd.gallery_action == 3);
    cmd = {}; HOST_CHECK(set_field(c, "gameplay.gallery.close", Value::of(true), rt) == FieldStatus::Ok && cmd.gallery_action == PSU_GALLERY_CLOSE);
    HOST_CHECK(set_field(c, "engine.display.width", Value::of(1u), rt) == FieldStatus::ReadOnly);
    s.live_available = 0;
    HOST_CHECK(set_field(c, "gameplay.uiscale.percent", Value::of(75u), rt) == FieldStatus::Unavailable);
    s.live_available = PSU_TEST_UI_SCALE;
    HOST_CHECK(set_field(c, "gameplay.uiscale.percent", Value::of(101u), rt) == FieldStatus::Invalid);
    s.live_available = PSU_TEST_RATE | PSU_TEST_CAMERA | PSU_TEST_LOD | PSU_TEST_AF | PSU_TEST_B_ACTION |
                       PSU_TEST_GRAPHICS | PSU_TEST_UI_SCALE | PSU_TEST_FOV | PSU_TEST_GALLERY;
    /* Engine anchors: live values, mutation between reads, unavailable profile/pointer. */
    mem.u32(0xA6C750, 1920); mem.u32(0xA6C754, 1080); mem.u32(0x93FE90, 28);
    HOST_CHECK(get_field(c, "engine.display.width", rt, v) == FieldStatus::Ok && v.u == 1920);
    mem.u32(0xA6C750, 2560);
    HOST_CHECK(get_field(c, "engine.display.width", rt, v) == FieldStatus::Ok && v.u == 2560);
    mem.u32(0xD5CF5C, 1); mem.u32(0xD50F30 + 4, 0x200000); mem.u32(0x200004, 0x300000);
    for (int i = 0; i < 16; ++i) mem.f32(0x300000 + 0x10 + i * 4, (float)i);
    HOST_CHECK(get_field(c, "engine.camera.view3", rt, v) == FieldStatus::Ok && v.f == 3.0);
    mem.f32(0x300000 + 0x10 + 3 * 4, 7.5f);
    HOST_CHECK(get_field(c, "engine.camera.view3", rt, v) == FieldStatus::Ok && v.f == 7.5);
    mem.u32(0xD5CF5C, 99); /* invalid index => unavailable, no stale value */
    HOST_CHECK(get_field(c, "engine.camera.view3", rt, v) == FieldStatus::Unavailable);
    HOST_CHECK(get_field(c, "engine.display.width", rt, v) == FieldStatus::Ok);
    Runtime other = rt; other.executable = 2; /* online/other profile has no verified anchors */
    HOST_CHECK(get_field(c, "engine.display.width", other, v) == FieldStatus::Unavailable);
    HOST_CHECK(get_field(c, "pacing.framerate.rate", other, v) == FieldStatus::Ok);
    HOST_CHECK(get_field(c, "engine.display.width", rt, v) == FieldStatus::Ok);
    /* Non-readable region reports Failed rather than a stale value. */
    MockMemory empty; Runtime no_mem = rt; no_mem.memory = &empty;
    HOST_CHECK(get_field(c, "engine.display.width", no_mem, v) == FieldStatus::Failed);
    /* Light record offsets, joystick raw state, CSD canvas, icon queue, audio. */
    mem.u32(0xD6D134, 1); mem.u32(0xD6D198 - 0x34, 1); mem.u32(0xD6D198 - 0x30, 5);
    mem.f32(0xD6D198 + 0x60, 1.5f); mem.f32(0xD6D198 + 0x6c, -2.0f);
    HOST_CHECK(get_field(c, "engine.light.enabled0", rt, v) == FieldStatus::Ok && v.b);
    HOST_CHECK(get_field(c, "engine.light.type0", rt, v) == FieldStatus::Ok && v.u == 5);
    HOST_CHECK(get_field(c, "engine.light.position0", rt, v) == FieldStatus::Ok && v.f == 1.5);
    HOST_CHECK(get_field(c, "engine.light.direction0", rt, v) == FieldStatus::Ok && v.f == -2.0);
    mem.u32(0xA71400, 0x1234); mem.f32(0xA71400 + 0x10, 0.25f); mem.u32(0xA71400 + 0x20, 1);
    HOST_CHECK(get_field(c, "engine.input.pad.action_mask0", rt, v) == FieldStatus::Ok && v.u == 0x1234);
    HOST_CHECK(get_field(c, "engine.input.pad.axis0", rt, v) == FieldStatus::Ok && v.f == 0.25);
    HOST_CHECK(get_field(c, "engine.input.pad.enabled0", rt, v) == FieldStatus::Ok && v.b);
    mem.u32(0xA712F8 + 0x2c, 0x400000); mem.i32(0xA712F8 + 0x6c, -1000); mem.u32(0xA712F8 + 0x7c, 2);
    HOST_CHECK(get_field(c, "engine.input.device.xmin0", rt, v) == FieldStatus::Ok && v.i == -1000);
    HOST_CHECK(get_field(c, "engine.input.device.ff_actuators0", rt, v) == FieldStatus::Ok && v.u == 2);
    mem.f32(0xA715FC, 1280.f); mem.f32(0xA715FC + 0x18, 1.777f);
    HOST_CHECK(get_field(c, "world.csd.canvas.0", rt, v) == FieldStatus::Ok && v.f == 1280.f);
    HOST_CHECK(get_field(c, "world.csd.canvas.6", rt, v) == FieldStatus::Ok && v.f > 1.7f && v.f < 1.8f);
    mem.u32(0xD5E8B8, 0x500000); mem.u32(0x500000 + 0x24, 17);
    HOST_CHECK(get_field(c, "world.radar.icon_queue_count", rt, v) == FieldStatus::Ok && v.u == 17);
    mem.u32(0xA6AA7C, 0x600000); mem.u32(0x600000 + 0x5cc, 4); mem.f32(0x600000 + 0x5ac, 0.5f);
    HOST_CHECK(get_field(c, "world.audio.se_active_count", rt, v) == FieldStatus::Ok && v.u == 4);
    HOST_CHECK(get_field(c, "world.audio.se_gain", rt, v) == FieldStatus::Ok && v.f == 0.5f);
    /* Unavailable controls name the required flag/capability instead of a bare
       "unavailable" readout, and a debug frontend prepares the graphics owner
       without enabling any rendering policy. */
    {
        PsuDebugSnapshot d{};
        d.executable = EXEC_AOTI_OFFLINE;
        d.live_available = 0;
        d.features = (1u << FEATURE_DEBUG) | (1u << FEATURE_UI) | (1u << FEATURE_GRAPHICS) |
                     (1u << FEATURE_LIVE_GRAPHICS_TEST);
        d.graphics.available = (1u << GL_COUNT) - 1;
        d.graphics.available &= ~(GL_BIT(GL_GRADE) | GL_BIT(GL_GRADE_GAMMA) | GL_BIT(GL_GRADE_SAT) |
                                  GL_BIT(GL_CAPTURE));
        PsuDebugCommand dcmd{};
        Runtime drt; drt.snapshot = &d; drt.command = &dcmd; drt.memory = &mem; drt.executable = EXEC_AOTI_OFFLINE;
        drt.writable = true;
        Value dv;
        HOST_CHECK(get_field(c, "graphics.effects.grade", drt, dv) == FieldStatus::Unavailable);
        const FieldDef* grade = c.find("graphics.effects.grade");
        HOST_CHECK(grade && field_unavailable_reason(*grade, drt) &&
                   std::strstr(field_unavailable_reason(*grade, drt), "display-grade hook") &&
                   std::strstr(field_unavailable_reason(*grade, drt), "supported scene target"));
        HOST_CHECK(get_field(c, "graphics.rendering.capture", drt, dv) == FieldStatus::Unavailable);
        const FieldDef* capture = c.find("graphics.rendering.capture");
        HOST_CHECK(capture && field_unavailable_reason(*capture, drt) &&
                   std::strstr(field_unavailable_reason(*capture, drt), "GraphicsCapture=1"));
        HOST_CHECK(get_field(c, "pacing.framerate.rate", drt, dv) == FieldStatus::Unavailable);
        const FieldDef* rate = c.find("pacing.framerate.rate");
        HOST_CHECK(rate && field_unavailable_reason(*rate, drt) &&
                   std::strstr(field_unavailable_reason(*rate, drt), "HighFPS=1"));
        d.features &= ~(1u << FEATURE_UI);
        HOST_CHECK(get_field(c, "gameplay.uiscale.percent", drt, dv) == FieldStatus::Unavailable);
        const FieldDef* uiscale = c.find("gameplay.uiscale.percent");
        HOST_CHECK(uiscale && field_unavailable_reason(*uiscale, drt) &&
                   std::strstr(field_unavailable_reason(*uiscale, drt), "UI=1"));
        /* Debug prep stages the graphics owner: its ordinary live controls are
           available without enabling any effect policy flag. */
        HOST_CHECK(get_field(c, "graphics.rendering.msaa", drt, dv) == FieldStatus::Ok);
        HOST_CHECK(get_field(c, "graphics.lighting.per_pixel", drt, dv) == FieldStatus::Ok);
        /* Prepared controls still name the capability they wait for. */
        d.graphics.available &= ~GL_BIT(GL_MSAA);
        d.features &= ~(1u << FEATURE_LIVE_GRAPHICS_TEST);
        HOST_CHECK(get_field(c, "graphics.rendering.msaa", drt, dv) == FieldStatus::Unavailable);
        const FieldDef* msaa = c.find("graphics.rendering.msaa");
        HOST_CHECK(msaa && field_unavailable_reason(*msaa, drt) &&
                   std::strstr(field_unavailable_reason(*msaa, drt), "LiveGraphicsTesting=1"));
        d.features |= (1u << FEATURE_LIVE_GRAPHICS_TEST);
        d.graphics.available |= GL_BIT(GL_MSAA);
        d.features &= ~(1u << FEATURE_UI);
        HOST_CHECK(get_field(c, "gameplay.scenecamera.fov", drt, dv) == FieldStatus::Unavailable);
        d.features &= ~(1u << FEATURE_LIVE_GRAPHICS_TEST);
        const FieldDef* fov = c.find("gameplay.scenecamera.fov");
        HOST_CHECK(fov && field_unavailable_reason(*fov, drt) &&
                   std::strstr(field_unavailable_reason(*fov, drt), "LiveGraphicsTesting=1"));
        d.features |= (1u << FEATURE_LIVE_GRAPHICS_TEST);
        d.executable = 2;
        HOST_CHECK(get_field(c, "gameplay.gallery.types", drt, dv) == FieldStatus::Unavailable);
        const FieldDef* gallery = c.find("gameplay.gallery.types");
        HOST_CHECK(gallery && field_unavailable_reason(*gallery, drt) &&
                   std::strstr(field_unavailable_reason(*gallery, drt), "AOTI offline"));
        d.executable = EXEC_AOTI_OFFLINE;
        /* With the precision flags enabled, display grade becomes available
           when the runtime advertises it. */
        d.features |= (1u << FEATURE_UI) | (1u << FEATURE_SCENE_PRECISION) | (1u << FEATURE_PRESENT_PRECISION);
        d.graphics.available |= GL_BIT(GL_GRADE) | GL_BIT(GL_GRADE_GAMMA) | GL_BIT(GL_GRADE_SAT);
        HOST_CHECK(get_field(c, "graphics.effects.grade", drt, dv) == FieldStatus::Ok);
    }
    /* Anchor constants match the checked-in AOTI offline profile. */
    const EngineAnchors* a = engine_anchors(EXEC_AOTI_OFFLINE);
    HOST_CHECK(a && a->screen_width == 0x00a6c750u && a->screen_height == 0x00a6c754u && a->camera_index == 0x00d5cf5cu &&
               a->camera_table == 0x00d50f30u && a->light_records == 0x00d6d198u && a->csd_canvas0 == 0x00a715fcu &&
               a->joystick_actions == 0x00a71400u && a->audio_se_owner_ptr == 0x00a6aa7cu);
    HOST_CHECK(engine_anchors(2) == nullptr);
    puts("contract: generic provider, live reads, validation, command mapping, engine anchors/profile gating PASS");
    return 0;
}
'''
# Remove an accidental label kept for readability in the fixture.
source = source.replace("        Snapshot:;\n", "")
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp) / 'test.cpp'
    p.write_text(source)
    exe = Path(tmp) / 'test'
    subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
                    '-I' + str(root / 'debug'), '-I' + str(root), str(p), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
