#pragma once
/* Shared catalog assembled from the per-area providers. The ImGui panel and
   the socket service both use this one instance, so enumeration, reads and
   writes can never drift between the human and machine interfaces. */
#include "providers/engine_fields.h"
#include "providers/world_fields.h"
#include "providers/graphics_fields.h"
#include "providers/pacing_fields.h"
#include "providers/gameplay_fields.h"
#include "providers/workspace_fields.h"

namespace psu_debug
{
inline bool build_default_catalog(DebugCatalog& c)
{
    const std::size_t windows = c.window_count(), fields = c.field_count();
    register_engine_fields(c);
    register_world_fields(c);
    register_graphics_fields(c);
    register_pacing_fields(c);
    register_gameplay_fields(c);
    register_workspace_fields(c);
    return c.window_count() > windows && c.field_count() > fields;
}
inline const DebugCatalog& default_catalog()
{
    static DebugCatalog catalog;
    static const bool built = build_default_catalog(catalog);
    (void)built;
    return catalog;
}
} // namespace psu_debug
