#pragma once
/* Developer workspace presentation state. Only window visibility, layout and
   collapse state live here; gameplay/session settings never do. Header-only
   and free of ImGui so host tests can exercise layout and persistence. */
#include "debug_contract.h"
#include <cstdio>
#include <cstring>
#include <cmath>

namespace psu_debug
{
struct WorkspaceToolState
{
    bool visible = false;
    bool applied = false;
    bool collapsed = false;
    float x = 0.f, y = 0.f, w = 0.f, h = 0.f;
};
struct WorkspaceState
{
    static constexpr unsigned kMax = DebugCatalog::kWindows;
    WorkspaceToolState tools[kMax]{};
    bool initialized = false;
    bool dirty = false;
};
struct WorkspaceGridMetrics
{
    float gap, top, min_w, min_h, max_w, max_h;
};
/* One shared source for default tool sizing and clamping. Default cells stay
   compact; tools remain resizable up to the viewport through the normal
   window constraints. */
inline WorkspaceGridMetrics workspace_grid_metrics(float scale)
{
    if (!std::isfinite(scale) || scale <= 0.f)
        scale = 1.f;
    return {6.f * scale, 30.f * scale, 260.f * scale, 140.f * scale, 380.f * scale, 300.f * scale};
}
inline void workspace_clamp(WorkspaceState& ws, unsigned index, float width, float height, float scale);
/* Default grid: columns are chosen from the scale-adjusted minimum cell
   width so every cell stays on screen when the screen can fit one cell.
   Invalid/zero dimensions and scale fall back to 1280x720 at scale 1. */
inline void workspace_reset_layout(WorkspaceState& ws, const DebugCatalog& catalog, float width, float height,
                                   float scale)
{
    if (!std::isfinite(scale) || scale <= 0.f)
        scale = 1.f;
    if (!std::isfinite(width) || width <= 0.f)
        width = 1280.f;
    if (!std::isfinite(height) || height <= 0.f)
        height = 720.f;
    const unsigned count = catalog.window_count() > WorkspaceState::kMax ? WorkspaceState::kMax
                                                                        : (unsigned)catalog.window_count();
    const WorkspaceGridMetrics metrics = workspace_grid_metrics(scale);
    const float gap = metrics.gap;
    const float top = metrics.top; /* keep the workspace menu bar clear */
    const float min_w = metrics.min_w;
    const float min_h = metrics.min_h;
    const float max_w = metrics.max_w;
    const float max_h = metrics.max_h;
    unsigned columns = 3;
    if (width < 3.f * min_w + 4.f * gap)
        columns = 2;
    if (width < 2.f * min_w + 3.f * gap)
        columns = 1;
    const unsigned rows = count ? (count + columns - 1) / columns : 1u;
    const float avail_w = (width - gap * float(columns + 1)) / float(columns);
    const float avail_h = (height - top - gap * float(rows + 1)) / float(rows);
    auto fit_cell = [](float avail, float lo, float hi) -> float
    {
        if (!std::isfinite(avail) || avail <= 0.f)
            return 1.f;
        float cell = avail;
        if (cell > hi)
            cell = hi;
        if (cell < lo)
            cell = avail < lo ? avail : lo;
        return cell < 1.f ? 1.f : cell;
    };
    const float cell_w = fit_cell(avail_w, min_w, max_w);
    const float cell_h = fit_cell(avail_h, min_h, max_h);
    for (unsigned i = 0; i < WorkspaceState::kMax; ++i)
    {
        WorkspaceToolState t{};
        if (i < count)
        {
            const WindowDef* w = catalog.window_at(i);
            t.visible = w ? w->default_open : false;
            t.applied = false;
            t.collapsed = false;
            const unsigned col = i % columns, row = i / columns;
            t.x = gap + float(col) * (cell_w + gap);
            t.y = top + gap + float(row) * (cell_h + gap);
            t.w = cell_w;
            t.h = cell_h;
        }
        ws.tools[i] = t;
    }
    if (width < gap * float(columns + 1) || height < top + gap * float(rows + 1))
    {
        for (unsigned i = 0; i < count; ++i)
            workspace_clamp(ws, i, width, height, scale);
    }
    ws.initialized = true;
    ws.dirty = true;
}
/* Keep one tool inside the current screen. Non-finite state is repaired and
   sizes stay finite and positive; invalid screen dimensions leave the tool
   untouched after that repair. */
inline void workspace_clamp(WorkspaceState& ws, unsigned index, float width, float height, float scale)
{
    if (index >= WorkspaceState::kMax)
        return;
    if (!std::isfinite(scale) || scale <= 0.f)
        scale = 1.f;
    const WorkspaceGridMetrics metrics = workspace_grid_metrics(scale);
    const float gap = metrics.gap;
    const float top = metrics.top;
    const float min_w = metrics.min_w;
    const float min_h = metrics.min_h;
    WorkspaceToolState& t = ws.tools[index];
    if (!std::isfinite(t.x))
        t.x = gap;
    if (!std::isfinite(t.y))
        t.y = top;
    if (!std::isfinite(t.w) || t.w < min_w)
        t.w = min_w;
    if (!std::isfinite(t.h) || t.h < min_h)
        t.h = min_h;
    if (!std::isfinite(width) || width <= 0.f || !std::isfinite(height) || height <= 0.f)
        return;
    const float limit_w = width - 2.f * gap;
    const float limit_h = height - top - gap;
    if (t.w > limit_w)
        t.w = limit_w;
    if (t.h > limit_h)
        t.h = limit_h > 1.f ? limit_h : 1.f;
    if (t.w < 1.f)
        t.w = 1.f;
    if (t.h < 1.f)
        t.h = 1.f;
    if (t.x < gap)
        t.x = gap;
    if (t.y < top)
        t.y = top;
    const float max_x = width - gap - t.w;
    const float max_y = height - gap - t.h;
    if (t.x > max_x)
        t.x = max_x;
    if (t.y > max_y)
        t.y = max_y;
    if (t.x < 0.f)
        t.x = 0.f;
    if (t.y < 0.f)
        t.y = 0.f;
}
inline int workspace_format(const WorkspaceState& ws, const DebugCatalog& catalog, char* out, std::size_t capacity)
{
    if (!out || capacity == 0)
        return 0;
    const std::size_t count =
        catalog.window_count() < WorkspaceState::kMax ? catalog.window_count() : WorkspaceState::kMax;
    for (std::size_t i = 0; i < count; ++i)
    {
        const WorkspaceToolState& t = ws.tools[i];
        if (!std::isfinite(t.x) || !std::isfinite(t.y) || !std::isfinite(t.w) || !std::isfinite(t.h) || t.w <= 0.f ||
            t.h <= 0.f)
            return 0;
    }
    int used = std::snprintf(out, capacity, "PSU_WORKSPACE_LAYOUT 1\n");
    if (used < 0 || std::size_t(used) >= capacity)
        return 0;
    for (std::size_t i = 0; i < count; ++i)
    {
        const WindowDef* w = catalog.window_at(i);
        if (!w)
            continue;
        const WorkspaceToolState& t = ws.tools[i];
        int n = std::snprintf(out + used, capacity - std::size_t(used),
                              "tool %s visible %d collapsed %d x %.9g y %.9g w %.9g h %.9g\n", w->id,
                              t.visible ? 1 : 0, t.collapsed ? 1 : 0, t.x, t.y, t.w, t.h);
        if (n < 0 || std::size_t(used) + std::size_t(n) >= capacity)
            return 0;
        used += n;
    }
    return used;
}
/* Strict, versioned parser. The first non-empty line must be the exact version
   header; malformed recognized records reject the file and leave `ws` at
   `defaults`. Unknown record types and unknown tool ids are ignored so a
   newer writer cannot corrupt an older reader's layout. */
inline bool workspace_parse(const WorkspaceState& defaults, WorkspaceState& ws, const DebugCatalog& catalog,
                            const char* text)
{
    ws = defaults;
    if (!text)
        return false;
    WorkspaceState parsed = defaults;
    bool header_seen = false;
    bool seen[WorkspaceState::kMax]{};
    unsigned matched = 0;
    char line[256];
    const char* p = text;
    while (*p)
    {
        const char* end = p;
        while (*end && *end != '\n' && *end != '\r')
            ++end;
        const std::size_t n = std::size_t(end - p);
        if (n >= sizeof(line))
            return false;
        std::memcpy(line, p, n);
        line[n] = 0;
        char* s = line;
        while (*s == ' ' || *s == '\t')
            ++s;
        char* tail = s + std::strlen(s);
        while (tail > s && (tail[-1] == ' ' || tail[-1] == '\t'))
            --tail;
        *tail = 0;
        if (*s)
        {
            if (!header_seen)
            {
                if (std::strcmp(s, "PSU_WORKSPACE_LAYOUT 1") != 0)
                    return false;
                header_seen = true;
            }
            else if (std::strncmp(s, "PSU_WORKSPACE_LAYOUT", 20) == 0)
                return false;
            else if (std::strncmp(s, "tool ", 5) == 0)
            {
                char id[48]{};
                int visible = 0, collapsed = 0, consumed = 0;
                float x = 0.f, y = 0.f, w = 0.f, h = 0.f;
                if (std::sscanf(s, "tool %47s visible %d collapsed %d x %f y %f w %f h %f%n", id, &visible,
                                &collapsed, &x, &y, &w, &h, &consumed) != 7)
                    return false;
                const char* rest = s + consumed;
                while (*rest == ' ' || *rest == '\t')
                    ++rest;
                if (*rest)
                    return false;
                if ((visible != 0 && visible != 1) || (collapsed != 0 && collapsed != 1))
                    return false;
                if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(w) || !std::isfinite(h) || w <= 0.f ||
                    h <= 0.f)
                    return false;
                for (std::size_t i = 0; i < catalog.window_count() && i < WorkspaceState::kMax; ++i)
                {
                    const WindowDef* win = catalog.window_at(i);
                    if (win && std::strcmp(win->id, id) == 0)
                    {
                        if (seen[i])
                            return false;
                        seen[i] = true;
                        WorkspaceToolState& t = parsed.tools[i];
                        t.visible = visible != 0;
                        t.collapsed = collapsed != 0;
                        t.x = x;
                        t.y = y;
                        t.w = w;
                        t.h = h;
                        t.applied = false;
                        ++matched;
                        break;
                    }
                }
            }
        }
        p = end;
        while (*p == '\n' || *p == '\r')
            ++p;
    }
    if (!header_seen || matched == 0)
        return false;
    parsed.initialized = true;
    parsed.dirty = false;
    for (unsigned i = 0; i < WorkspaceState::kMax; ++i)
        parsed.tools[i].applied = false;
    ws = parsed;
    return true;
}
} // namespace psu_debug
