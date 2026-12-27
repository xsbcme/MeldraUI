#pragma once
#include <functional>
#include <meldra/geometry/Geometry.h>
#include <meldra/graphics/Canvas.h>
#include <optional>
#include <span>
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
// Drawing-only callback. Bounds are screen pixels, already scaled and clipped; tint includes
// inherited alpha. Submit Canvas drawing only, never flow items, input or another window.
using NavigationIconSlot = std::function<void(
    meldra::graphics::Canvas &, const meldra::geometry::Rect &boundsPx, meldra::Color tint, bool active)>;
struct NavigationItem
{
    int value;
    const char *id;
    std::string_view label;
    std::optional<IconName> icon;
    bool disabled = false;
    // Replaces the built-in glyph without submitting another item or changing navigation focus.
    NavigationIconSlot iconSlot;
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
