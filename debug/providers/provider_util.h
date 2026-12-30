#pragma once
#include "../debug_contract.h"

namespace psu_debug
{
inline bool add_bool(DebugCatalog& c, const char* id, const char* label, const char* win, const char* sec,
                     unsigned flags, ReadFn read, WriteFn write = nullptr, AvailableFn avail = nullptr,
                     uintptr_t arg = 0, const char* source = "", ReasonFn reason = nullptr)
{
    FieldDef f;
    f.id = id;
    f.label = label;
    f.window = win;
    f.section = sec;
    f.kind = Kind::Bool;
    f.flags = flags;
    f.arg = arg;
    f.read = read;
    f.write = write;
    f.available = avail;
    f.reason = reason;
    f.source = source;
    return c.add(f);
}
inline bool add_int(DebugCatalog& c, const char* id, const char* label, const char* win, const char* sec,
                    unsigned flags, int64_t lo, int64_t hi, ReadFn read, WriteFn write = nullptr,
                    AvailableFn avail = nullptr, uintptr_t arg = 0, const char* source = "",
                    ReasonFn reason = nullptr)
{
    FieldDef f;
    f.id = id;
    f.label = label;
    f.window = win;
    f.section = sec;
    f.kind = Kind::Int;
    f.flags = flags;
    f.min_i = lo;
    f.max_i = hi;
    f.arg = arg;
    f.read = read;
    f.write = write;
    f.available = avail;
    f.reason = reason;
    f.source = source;
    return c.add(f);
}
inline bool add_uint_range(DebugCatalog& c, const char* id, const char* label, const char* win, const char* sec,
                           unsigned flags, uint64_t lo, uint64_t hi, ReadFn read, WriteFn write = nullptr,
                           AvailableFn avail = nullptr, uintptr_t arg = 0, const char* source = "",
                           const Choice* choices = nullptr, unsigned choice_count = 0, ReasonFn reason = nullptr)
{
    FieldDef f;
    f.id = id;
    f.label = label;
    f.window = win;
    f.section = sec;
    f.kind = Kind::UInt;
    f.flags = flags;
    f.min_i = (int64_t)lo;
    f.max_u = hi;
    f.arg = arg;
    f.read = read;
    f.write = write;
    f.available = avail;
    f.reason = reason;
    f.source = source;
    f.choices = choices;
    f.choice_count = choice_count;
    return c.add(f);
}
inline bool add_uint(DebugCatalog& c, const char* id, const char* label, const char* win, const char* sec,
                     unsigned flags, uint64_t hi, ReadFn read, WriteFn write = nullptr, AvailableFn avail = nullptr,
                     uintptr_t arg = 0, const char* source = "", const Choice* choices = nullptr,
                     unsigned choice_count = 0, ReasonFn reason = nullptr)
{
    return add_uint_range(c, id, label, win, sec, flags, 0, hi, read, write, avail, arg, source, choices,
                          choice_count, reason);
}
inline bool add_u64(DebugCatalog& c, const char* id, const char* label, const char* win, const char* sec,
                    unsigned flags, uint64_t hi, ReadFn read, AvailableFn avail = nullptr, uintptr_t arg = 0,
                    const char* source = "", ReasonFn reason = nullptr)
{
    FieldDef f;
    f.id = id;
    f.label = label;
    f.window = win;
    f.section = sec;
    f.kind = Kind::UInt64;
    f.flags = flags;
    f.max_u = hi;
    f.arg = arg;
    f.read = read;
    f.available = avail;
    f.reason = reason;
    f.source = source;
    return c.add(f);
}
inline bool add_float(DebugCatalog& c, const char* id, const char* label, const char* win, const char* sec,
                      unsigned flags, double lo, double hi, ReadFn read, WriteFn write = nullptr,
                      AvailableFn avail = nullptr, uintptr_t arg = 0, const char* source = "",
                      ReasonFn reason = nullptr)
{
    FieldDef f;
    f.id = id;
    f.label = label;
    f.window = win;
    f.section = sec;
    f.kind = Kind::Float;
    f.flags = flags;
    f.min_f = lo;
    f.max_f = hi;
    f.arg = arg;
    f.read = read;
    f.write = write;
    f.available = avail;
    f.reason = reason;
    f.source = source;
    return c.add(f);
}
inline bool add_text(DebugCatalog& c, const char* id, const char* label, const char* win, const char* sec,
                     unsigned flags, ReadFn read, AvailableFn avail = nullptr, uintptr_t arg = 0,
                     const char* source = "", ReasonFn reason = nullptr)
{
    FieldDef f;
    f.id = id;
    f.label = label;
    f.window = win;
    f.section = sec;
    f.kind = Kind::Text;
    f.flags = flags | F_READ_ONLY;
    f.arg = arg;
    f.read = read;
    f.available = avail;
    f.reason = reason;
    f.source = source;
    return c.add(f);
}
inline bool add_action(DebugCatalog& c, const char* id, const char* label, const char* win, const char* sec,
                       unsigned flags, WriteFn write, AvailableFn avail = nullptr, uintptr_t arg = 0,
                       const char* source = "", ReasonFn reason = nullptr)
{
    FieldDef f;
    f.id = id;
    f.label = label;
    f.window = win;
    f.section = sec;
    f.kind = Kind::Action;
    f.flags = flags;
    f.arg = arg;
    /* Action fields have no useful read value; the UI draws a button. */
    f.read = [](const Runtime&, uintptr_t, Value& v) -> bool
    {
        v = Value::of(true);
        return true;
    };
    f.write = write;
    f.available = avail;
    f.reason = reason;
    f.source = source;
    return c.add(f);
}
} // namespace psu_debug
