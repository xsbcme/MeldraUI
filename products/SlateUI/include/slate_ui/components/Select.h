#pragma once
#include <optional>
#include <slate_ui/Context.h>
#include <span>
#include <string_view>
namespace slate_ui
{
struct SelectOption
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
// Minimal architecture probe: single selection, native keyboard and disabled options.
bool Select(Context &ui, const char *id, std::span<const SelectOption> items, std::optional<int> &selected,
            float width = 0);
} // namespace slate_ui
