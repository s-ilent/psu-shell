#pragma once
#include <array>
#include <cstddef>
#include <string_view>

// Host-owned immutable descriptors after registration. Strings and callbacks
// must outlive the registry; register at startup, not while drawing a frame.
namespace debugui
{
template <class Context, std::size_t Capacity> class Registry
{
  public:
    struct Tool
    {
        std::string_view id, title, category;
        void (*draw)(const Context&) = nullptr;
    };
    constexpr bool add(Tool tool) noexcept
    {
        if (tool.id.empty() || tool.title.empty() || !tool.draw || count_ == Capacity || find(tool.id))
            return false;
        tools_[count_++] = tool;
        return true;
    }
    constexpr const Tool* at(std::size_t index) const noexcept
    {
        return index < count_ ? &tools_[index] : nullptr;
    }
    constexpr const Tool* find(std::string_view id) const noexcept
    {
        for (std::size_t i = 0; i < count_; ++i)
            if (tools_[i].id == id)
                return &tools_[i];
        return nullptr;
    }
    constexpr std::size_t size() const noexcept
    {
        return count_;
    }

  private:
    std::array<Tool, Capacity> tools_{};
    std::size_t count_ = 0;
};
} // namespace debugui
