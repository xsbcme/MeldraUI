#pragma once
#include <functional>
#include <optional>
#include <span>
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
struct NavigationItem
{
    int value;
    const char *id;
    std::string_view label;
    std::optional<IconName> icon;
    bool disabled = false;
};
struct NavigationMenuOptions
{
    bool horizontal = false, iconOnly = false, disabled = false;
    float gap = -1;
};
// Preserves the graphic/hit minimum when a very narrow allocation cannot contain it.
ControlSize MeasureNavigationMenu(Context &ui, std::span<const NavigationItem> items, float width,
                                  const NavigationMenuOptions &options = {});
// Flow-only navigation: no routing, page callbacks, shell or scrollbar. Caller owns selection.
bool NavigationMenu(Context &ui, const char *id, std::span<const NavigationItem> items, int &selected,
                    float width = 0, const NavigationMenuOptions &options = {});
// Scope for a labeled section; compose NavigationMenu or Collapse for nested groups.
void NavigationGroup(Context &ui, const char *id, std::string_view label,
                     const std::function<void()> &content, bool disabled = false);
} // namespace violet_ui
