#pragma once
/* One descriptor contract for the debug UI and the debug socket. Feature
   areas register typed fields in separate provider headers; this file owns
   reading, validation and write dispatch so no consumer draws or mutates a
   field by hand. */
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>
#include "debug_api.h"
#include "safe_memory.h"
#include "../core/feature_ids.h"

namespace psu_debug
{
enum class Kind : unsigned char
{
    Bool,
    Int,
    UInt,
    UInt64,
    Float,
    Text,
    Action
};
enum : unsigned
{
    F_READ_ONLY = 1,
    F_SESSION_ONLY = 2,
    F_ADVANCED = 4
};
struct Choice
{
    const char* label;
    int64_t value;
};
struct Value
{
    Kind kind = Kind::Text;
    bool b = false;
    int64_t i = 0;
    uint64_t u = 0;
    double f = 0;
    char text[192] = {};
    static Value of(bool x)
    {
        Value v;
        v.kind = Kind::Bool;
        v.b = x;
        return v;
    }
    static Value of(int x)
    {
        Value v;
        v.kind = Kind::Int;
        v.i = x;
        return v;
    }
    static Value of(unsigned x)
    {
        Value v;
        v.kind = Kind::UInt;
        v.u = x;
        return v;
    }
    static Value of(unsigned long x)
    {
        Value v;
        v.kind = Kind::UInt64;
        v.u = x;
        return v;
    }
    static Value of(unsigned long long x)
    {
        Value v;
        v.kind = Kind::UInt64;
        v.u = x;
        return v;
    }
    static Value of(long long x)
    {
        Value v;
        v.kind = Kind::Int;
        v.i = x;
        return v;
    }
    static Value of(float x)
    {
        Value v;
        v.kind = Kind::Float;
        v.f = x;
        return v;
    }
    static Value of(double x)
    {
        Value v;
        v.kind = Kind::Float;
        v.f = x;
        return v;
    }
    static Value of(const char* x)
    {
        Value v;
        v.kind = Kind::Text;
        if (x)
        {
            size_t n = std::strlen(x);
            if (n >= sizeof(v.text))
                n = sizeof(v.text) - 1;
            std::memcpy(v.text, x, n);
            v.text[n] = 0;
        }
        return v;
    }
};
struct SocketInfo
{
    bool started = false, listening = false;
    unsigned port = 0, clients = 0, requests = 0, errors = 0, dropped = 0;
    unsigned memory_reads = 0, memory_rejected = 0, memory_unstable = 0;
};
struct Runtime
{
    const PsuDebugSnapshot* snapshot = nullptr;
    PsuDebugCommand* command = nullptr;
    SafeMemory* memory = nullptr;
    const SocketInfo* socket = nullptr;
    unsigned executable = 0;
    bool writable = false;
};
using ReadFn = bool (*)(const Runtime&, uintptr_t, Value&);
using WriteFn = bool (*)(Runtime&, uintptr_t, const Value&);
using AvailableFn = bool (*)(const Runtime&, uintptr_t);
/* Returns the human-readable reason a field is currently unavailable (the
   required INI flag, driver capability or lifecycle state). */
using ReasonFn = const char* (*)(const Runtime&, uintptr_t);
struct FieldDef
{
    const char* id = "";
    const char* label = "";
    const char* window = "";
    const char* section = "";
    Kind kind = Kind::Text;
    unsigned flags = 0;
    const Choice* choices = nullptr;
    unsigned choice_count = 0;
    int64_t min_i = 0, max_i = 0;
    uint64_t max_u = UINT64_MAX;
    double min_f = 0, max_f = 0;
    uintptr_t arg = 0;
    ReadFn read = nullptr;
    WriteFn write = nullptr;
    AvailableFn available = nullptr;
    ReasonFn reason = nullptr;
    const char* source = "";
};
struct WindowDef
{
    const char* id = "";
    const char* title = "";
    const char* category = "Tools";
    bool default_open = true;
};
struct SectionDef
{
    const char* window = "";
    const char* id = "";
    const char* title = "";
};
class DebugCatalog
{
  public:
    static constexpr std::size_t kWindows = 8, kSections = 48, kFields = 512;
    /* Window ids are serialized as single tokens by the workspace layout
       format (max 47 bytes) and must not contain separators or control bytes. */
    bool add_window(const char* id, const char* title, const char* category = "Tools", bool default_open = true)
    {
        if (!valid_id(id) || !valid_text(title) || !valid_text(category) || window_count_ == kWindows ||
            find_window(id))
            return false;
        windows_[window_count_++] = {id, title, category, default_open};
        return true;
    }
    bool add_section(const char* window, const char* id, const char* title)
    {
        if (!valid_id(window) || !valid_id(id) || !valid_text(title) || !find_window(window) ||
            section_count_ == kSections || find_section(window, id))
            return false;
        sections_[section_count_++] = {window, id, title};
        return true;
    }
    bool add(const FieldDef& f)
    {
        if (!f.id || !*f.id || !f.label || !*f.label || !f.window || !f.section || field_count_ == kFields ||
            find(f.id) || !find_window(f.window) || !find_section(f.window, f.section) || !f.read)
            return false;
        if (f.kind == Kind::Bool || f.kind == Kind::Action)
        {
            if (f.min_i || f.max_i)
                return false;
        }
        fields_[field_count_++] = f;
        return true;
    }
    std::size_t window_count() const
    {
        return window_count_;
    }
    std::size_t section_count() const
    {
        return section_count_;
    }
    std::size_t field_count() const
    {
        return field_count_;
    }
    const WindowDef* window_at(std::size_t i) const
    {
        return i < window_count_ ? &windows_[i] : nullptr;
    }
    const SectionDef* section_at(std::size_t i) const
    {
        return i < section_count_ ? &sections_[i] : nullptr;
    }
    const FieldDef* field_at(std::size_t i) const
    {
        return i < field_count_ ? &fields_[i] : nullptr;
    }
    const WindowDef* find_window(const char* id) const
    {
        if (!id)
            return nullptr;
        for (std::size_t i = 0; i < window_count_; ++i)
            if (std::strcmp(windows_[i].id, id) == 0)
                return &windows_[i];
        return nullptr;
    }
    const SectionDef* find_section(const char* window, const char* id) const
    {
        if (!window || !id)
            return nullptr;
        for (std::size_t i = 0; i < section_count_; ++i)
            if (std::strcmp(sections_[i].window, window) == 0 && std::strcmp(sections_[i].id, id) == 0)
                return &sections_[i];
        return nullptr;
    }
    const FieldDef* find(const char* id) const
    {
        if (!id)
            return nullptr;
        for (std::size_t i = 0; i < field_count_; ++i)
            if (std::strcmp(fields_[i].id, id) == 0)
                return &fields_[i];
        return nullptr;
    }

  private:
    static bool valid_text(const char* s)
    {
        if (!s || !*s)
            return false;
        for (const unsigned char* p = (const unsigned char*)s; *p; ++p)
            if (*p < 0x20 || *p == 0x7f)
                return false;
        return true;
    }
    static bool valid_id(const char* s)
    {
        if (!valid_text(s))
            return false;
        std::size_t n = 0;
        for (const char* p = s; *p; ++p, ++n)
            if (n >= 47 || *p == ' ' || *p == '\t')
                return false;
        return n > 0;
    }
    WindowDef windows_[kWindows]{};
    SectionDef sections_[kSections]{};
    FieldDef fields_[kFields]{};
    std::size_t window_count_ = 0, section_count_ = 0, field_count_ = 0;
};
enum class FieldStatus : unsigned char
{
    Ok,
    Unknown,
    Unavailable,
    ReadOnly,
    Invalid,
    Failed
};
inline bool field_available(const FieldDef& f, const Runtime& rt)
{
    return !f.available || f.available(rt, f.arg);
}
/* Null when available; otherwise the specific reason to display. */
inline const char* field_unavailable_reason(const FieldDef& f, const Runtime& rt)
{
    if (field_available(f, rt))
        return nullptr;
    if (f.reason)
    {
        const char* reason = f.reason(rt, f.arg);
        if (reason && *reason)
            return reason;
    }
    return "unavailable";
}
inline bool value_valid(const FieldDef& f, const Value& v)
{
    switch (f.kind)
    {
    case Kind::Bool:
        return v.kind == Kind::Bool;
    case Kind::Action:
        return v.kind == Kind::Bool && v.b;
    case Kind::Int:
        if (v.kind != Kind::Int || v.i < f.min_i || v.i > f.max_i)
            return false;
        break;
    case Kind::UInt:
        if (v.kind != Kind::UInt || v.u > (uint64_t)UINT32_MAX || (int64_t)v.u < f.min_i || v.u > f.max_u)
            return false;
        break;
    case Kind::UInt64:
        if (v.kind != Kind::UInt64 || v.u > f.max_u)
            return false;
        break;
    case Kind::Float:
        if (v.kind != Kind::Float || !(v.f >= f.min_f && v.f <= f.max_f))
            return false;
        break;
    case Kind::Text:
        return false;
    }
    if (f.choices && f.choice_count)
    {
        for (unsigned i = 0; i < f.choice_count; ++i)
        {
            const Choice& c = f.choices[i];
            if ((f.kind == Kind::Int && v.i == c.value) || (f.kind == Kind::UInt && v.u == (uint64_t)c.value) ||
                (f.kind == Kind::UInt64 && v.u == (uint64_t)c.value))
                return true;
        }
        return false;
    }
    return true;
}
inline FieldStatus get_field(const DebugCatalog& catalog, const char* id, const Runtime& rt, Value& out)
{
    const FieldDef* f = catalog.find(id);
    if (!f)
        return FieldStatus::Unknown;
    if (!field_available(*f, rt))
        return FieldStatus::Unavailable;
    return f->read && f->read(rt, f->arg, out) ? FieldStatus::Ok : FieldStatus::Failed;
}
inline FieldStatus set_field(const DebugCatalog& catalog, const char* id, const Value& value, Runtime& rt)
{
    const FieldDef* f = catalog.find(id);
    if (!f)
        return FieldStatus::Unknown;
    if ((f->flags & F_READ_ONLY) || !f->write)
        return FieldStatus::ReadOnly;
    if (!field_available(*f, rt))
        return FieldStatus::Unavailable;
    if (!value_valid(*f, value))
        return FieldStatus::Invalid;
    if (!rt.writable || !rt.command)
        return FieldStatus::Unavailable;
    return f->write(rt, f->arg, value) ? FieldStatus::Ok : FieldStatus::Failed;
}
inline const char* field_status_name(FieldStatus s)
{
    switch (s)
    {
    case FieldStatus::Ok:
        return "ok";
    case FieldStatus::Unknown:
        return "unknown_field";
    case FieldStatus::Unavailable:
        return "unavailable";
    case FieldStatus::ReadOnly:
        return "read_only";
    case FieldStatus::Invalid:
        return "invalid_value";
    default:
        return "failed";
    }
}
/* Shared command builders; every provider funnels writes through these so the
   existing native validation and lifecycle owners remain the only mutators. */
inline bool emit_rate(Runtime& r, unsigned rate)
{
    if (!r.command)
        return false;
    r.command->mask = PSU_TEST_RATE;
    r.command->rate = rate;
    return true;
}
inline bool emit_camera(Runtime& r, bool on)
{
    if (!r.command)
        return false;
    r.command->mask = PSU_TEST_CAMERA;
    r.command->camera = on ? 1u : 0u;
    return true;
}
inline bool emit_lod(Runtime& r, bool on)
{
    if (!r.command)
        return false;
    r.command->mask = PSU_TEST_LOD;
    r.command->lod = on ? 1u : 0u;
    return true;
}
inline bool emit_af(Runtime& r, bool on)
{
    if (!r.command)
        return false;
    r.command->mask = PSU_TEST_AF;
    r.command->af = on ? 1u : 0u;
    return true;
}
inline bool emit_b_action(Runtime& r, unsigned action)
{
    if (!r.command)
        return false;
    r.command->mask = PSU_TEST_B_ACTION;
    r.command->b_action = action;
    return true;
}
inline bool emit_graphics(Runtime& r, unsigned action, unsigned value)
{
    if (!r.command)
        return false;
    r.command->mask = PSU_TEST_GRAPHICS;
    r.command->graphics_action = action;
    r.command->graphics_value = value;
    return true;
}
inline bool emit_ui_scale(Runtime& r, unsigned percent)
{
    if (!r.command)
        return false;
    r.command->mask = PSU_TEST_UI_SCALE;
    r.command->ui_scale = percent;
    return true;
}
inline bool emit_fov(Runtime& r, unsigned percent)
{
    if (!r.command)
        return false;
    r.command->mask = PSU_TEST_FOV;
    r.command->fov_percent = percent;
    return true;
}
inline bool emit_gallery(Runtime& r, unsigned action)
{
    if (!r.command)
        return false;
    r.command->mask = PSU_TEST_GALLERY;
    r.command->gallery_action = action;
    return true;
}
} // namespace psu_debug

#define PSU_DEBUG_READ(EXPR)                                                                                           \
    [](const psu_debug::Runtime& r, uintptr_t, psu_debug::Value& v) -> bool                                            \
    {                                                                                                                  \
        if (!r.snapshot)                                                                                               \
            return false;                                                                                              \
        v = psu_debug::Value::of(EXPR);                                                                                \
        return true;                                                                                                   \
    }
#define PSU_DEBUG_AVAIL(EXPR)                                                                                          \
    [](const psu_debug::Runtime& r, uintptr_t) -> bool                                                                 \
    {                                                                                                                  \
        return r.snapshot && (EXPR);                                                                                   \
    }
