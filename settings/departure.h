#pragma once

namespace psuset
{
enum class DepartureChoice
{
    Save,
    Discard,
    Cancel
};

// The caller performs the requested close/reload/switch only on success.
// Discard is permission to leave, not a mutation of the current draft.
template <class Prompt, class Save> bool allow_departure(bool dirty, Prompt prompt, Save save)
{
    if (!dirty)
        return true;
    switch (prompt())
    {
    case DepartureChoice::Save:
        return save();
    case DepartureChoice::Discard:
        return true;
    case DepartureChoice::Cancel:
    default:
        return false;
    }
}
} // namespace psuset
