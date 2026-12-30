#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <utility>

namespace psuset
{
using EditValues = std::vector<std::optional<std::string>>;
struct EditState
{
    EditValues game, plugin;
    static void trim(EditValues& v)
    {
        while (!v.empty() && !v.back())
            v.pop_back();
    }
    void normalize()
    {
        trim(game);
        trim(plugin);
    }
    bool operator==(const EditState& b) const
    {
        return game == b.game && plugin == b.plugin;
    }
};
class EditHistory
{
    static constexpr size_t limit = 64;
    EditState current;
    std::vector<EditState> past, future;
    unsigned group = 0;
    static void push(std::vector<EditState>& stack, const EditState& state)
    {
        if (stack.size() == limit)
            stack.erase(stack.begin());
        stack.push_back(state);
    }

  public:
    void reset(EditState state)
    {
        state.normalize();
        current = std::move(state);
        past.clear();
        future.clear();
        group = 0;
    }
    void observe(EditState state, unsigned active = 0)
    {
        state.normalize();
        if (state == current)
        {
            if (active != group)
                group = 0;
            return;
        }
        if (!active || active != group)
            push(past, current);
        current = std::move(state);
        future.clear();
        group = active;
    }
    bool can_undo() const
    {
        return !past.empty();
    }
    bool can_redo() const
    {
        return !future.empty();
    }
    std::optional<EditState> undo()
    {
        if (past.empty())
            return {};
        push(future, current);
        current = std::move(past.back());
        past.pop_back();
        group = 0;
        return current;
    }
    std::optional<EditState> redo()
    {
        if (future.empty())
            return {};
        push(past, current);
        current = std::move(future.back());
        future.pop_back();
        group = 0;
        return current;
    }
};
} // namespace psuset
