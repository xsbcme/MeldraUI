# VioletUI 0.15.0 · Navigation and pagination

[中文](api-navigation.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- NavigationMenu/Tabs expose selection rather than routing. Dropdown returns a frame-local optional<int> command without retained business callbacks.
- Tabs headers stay on one row with edge arrows on overflow. Selection or layout changes reveal the active tab; manual browsing preserves selection. Unset height keeps inline content, 0.f fills the parent, and positive LU bounds the total height with a fixed header and scrolling pane.
- Pagination pages start at 1, with total>=0 and pageSize>0. The application fetches data after Changed. Empty ranges are 0/0.
- Pagination becomes compact on narrow allocations without wrapping and restores on widening. layout/pageSizes are borrowed spans.
- iconSlot is a drawing-only Canvas callback: use its screen-pixel bounds and tint without another scale or input item. The active marker has a separate gutter; truncated labels expose a Tooltip.

## violet_ui/components/NavigationMenu.h

```cpp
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
```

## violet_ui/components/Dropdown.h

```cpp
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
```

## violet_ui/components/Tabs.h

```cpp
#pragma once
#include <optional>
#include <violet_ui/Context.h>
#include <violet_ui/components/TabPane.h>
namespace violet_ui
{
struct TabsOptions
{
    bool disabled = false;
    // Total height in LU: unset = natural inline content, 0 = fill available height, positive = fixed.
    // A bounded height keeps the single-row header fixed and scrolls only the selected pane.
    // The parent must provide a bounded, non-scrolling allocation (MenuOptions.pageScroll=false).
    std::optional<float> height;
    // false gives bounded content its own stationary allocation (e.g. a fill Table).
    bool bodyScroll = true;
};
// Only the selected content slot is invoked, once per frame. Unknown selection renders no pane.
// Headers never wrap; overflow shows edge arrows. Selection/geometry changes reveal the active tab.
// Manual arrow scrolling is retained until selection or geometry changes; business selection is caller-owned.
bool Tabs(Context &ui, const char *id, std::span<const TabPane> panes, int &selected,
          const TabsOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/TabPane.h

```cpp
#pragma once
#include <functional>
#include <string_view>
namespace violet_ui
{
// Synchronous content slot borrowed by Tabs for this draw only. IDs and values must be unique.
struct TabPane
{
    int value;
    const char *id;
    std::string_view label;
    std::function<void()> content;
    bool disabled = false;
};
} // namespace violet_ui
```

## violet_ui/components/Pagination.h

```cpp
#pragma once
#include <span>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
struct PaginationState
{
    int currentPage = 1; // One-based; caller owns both values.
    int pageSize = 10;
};
enum class PaginationPart
{
    Total,
    Sizes,
    Previous,
    Pager,
    Next,
    Jumper
};
inline constexpr PaginationPart DefaultPaginationLayout[]{PaginationPart::Previous, PaginationPart::Pager,
                                                          PaginationPart::Next};
inline constexpr int DefaultPaginationPageSizes[]{10, 20, 50, 100};
struct PaginationOptions
{
    std::span<const PaginationPart> layout = DefaultPaginationLayout;
    std::span<const int> pageSizes = DefaultPaginationPageSizes;
    int pagerCount = 7; // Odd, 5..21; includes the ellipsis buttons in the full presentation.
    float gap = -1;     // LU; -1 inherits Theme, 0 removes gaps.
    bool disabled = false;
    bool background = false;
    bool hideOnSinglePage = false;
    bool alignEnd = false; // Place the pagination controls at the trailing edge of the allocation.
};
struct PaginationInfo
{
    int currentPage = 1, pageCount = 1;
    int firstItem = 0, lastItem = 0; // One-based inclusive range; both zero for an empty data set.
};
struct PaginationResult
{
    bool currentPageChanged = false, pageSizeChanged = false;
    bool Changed() const
    {
        return currentPageChanged || pageSizeChanged;
    }
};
// Pure, no drawing session required. total >= 0, pageSize > 0; currentPage is clamped in the result only.
PaginationInfo GetPaginationInfo(int total, const PaginationState &state);
// Pure measurement inside StyleScope. width is an explicit available LU width (0 means zero space).
ControlSize MeasurePagination(Context &ui, int total, const PaginationState &state, float width,
                              const PaginationOptions &options = {});
// width=0 uses current available LU width. Normalizes an out-of-range page even when disabled/hidden.
// When the full row cannot fit, layouts containing Pager show current/total and requested prev/next only.
// Both presentations stay on one line; widening restores the full layout without changing values.
// Size selection resets to page 1. Jumper commits on Enter. Spans are borrowed only during this call.
PaginationResult Pagination(Context &ui, const char *id, int total, PaginationState &state, float width = 0,
                            const PaginationOptions &options = {});
} // namespace violet_ui
```
