#pragma once
#include "Popover.h"
#include <optional>
#include <span>
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
struct DropdownItem
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false, divided = false;
    std::optional<IconName> icon;
    TextTone tone = TextTone::Normal;
};
struct DropdownOptions
{
    float width = 200, maxHeight = 320;
    bool disabled = false;
    PopoverSide side = PopoverSide::Bottom;
    PopoverAlignment alignment = PopoverAlignment::Start;
};
// reference follows Popover's one-native-item contract. Returns an action only on activation;
// does not execute commands, save selection or retain the callback/items.
std::optional<int> Dropdown(Context &ui, const char *id, std::span<const DropdownItem> items,
                            const std::function<bool()> &reference, const DropdownOptions &options = {});
} // namespace violet_ui
