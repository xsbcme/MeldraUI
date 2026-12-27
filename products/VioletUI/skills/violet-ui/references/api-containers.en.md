# VioletUI 0.15.0 · Product menu and containers

[中文](api-containers.md) | **English**

[API index](api-index.en.md)

Generated from public headers. Declarations, parameter types, default values and comments are copied without C++ parsing. Do not edit this generated reference.

- DrawMenu Page has id/title/description/icon. MenuOptions exposes movable/resizable/minimum/footerText. The overlay callback runs after page content.
- Pass Card logical sizeLU; header/body/footer execute at most once with independently scrolling body. Automatic footer height uses the prior frame; supply footerHeight for explicit allocation.
- Product Scrollbar uses shared 4-LU hover bars with a stable internal 8-LU rail per enabled axis, outside content and without caller padding. Callers own Collapse state.
- MenuOptions.pageScroll defaults to true. Use false with Tabs.height=0.f for a fixed header and pane-owned scrolling. In Card, use bodyScroll=false to avoid an outer scroll region.
- sidebarCollapsible defaults to false for the original icon rail. When enabled, the application sets sidebarExpandedWidth; narrow windows collapse instead of squeezing it. sidebarAutoCollapse uses sidebarBreakpoint and the minimum body allocation, hiding the toggle and reclaiming its navigation space while automatically collapsed.
- MenuState::sidebarCollapsed stores the manual preference only; responsive collapse preserves it and widening restores it. The application owns persistence. Toggle release updates the preference for the next frame without replaying slots. Localize sidebarCollapseLabel/sidebarExpandLabel.
- brandText/brandIconSlot provide a compact logo + name row with a centered logo when collapsed; brandSlot overrides the row and receives padded content dimensions in LU and effective collapsed mode, runs at most once and is clipped. Page.iconSlot/NavigationItem.iconSlot receive Canvas, a screen-pixel rectangle, alpha-inclusive tint and active: draw only, with no flow controls or input items. Page contains a callback; use const arrays rather than constexpr.
- With sidebarCollapsible enabled and no explicit components.menu.navigationTop, the brand-to-navigation section gap uses spacing.xl (24 LU by default) in both modes, independently of navigation item spacing. The bottom toggle defaults to a 38-LU allocation with 6 LU above and below; explicit navigationTop still controls the navigation start.
- Card width/height reuse shared Dimension: Auto natural height, Fixed, Fill and min/max. CardSlots measureHeader/measureBody/measureFooter measure only content; MeasureCard returns the natural border box at an allocated width without drawing. Shared Grid lays out arbitrary nodes through pure measurement and DrawLayout; it is component-independent.

## violet_ui/Menu.h

```cpp
#pragma once
#include "Context.h"
#include "components/NavigationMenu.h"
#include <functional>
#include <meldra/containers/Container.h>
#include <meldra/core/Types.h>
#include <span>
#include <string_view>
namespace violet_ui
{
struct Page
{
    const char *id;
    std::string_view title, description;
    IconName icon = IconName::Grid;
    NavigationIconSlot iconSlot; // Optional drawing-only replacement for icon.
};
struct MenuState
{
    int selectedPage = 0;
    meldra::containers::Placement placement;
    // Caller-owned manual preference. Temporary responsive collapse never overwrites it.
    // Persist this bool in application settings if it should survive process restarts.
    bool sidebarCollapsed = false;
};
struct MenuOptions
{
    bool movable = true;
    bool resizable = true;
    meldra::geometry::Size minimum{360, 300};
    std::string_view footerText; // Borrowed for this call; fixed below navigation. Empty hides the footer.
    bool pageScroll = true; // false: bounded page viewport; the page owns scrolling (e.g. Tabs.height=0).
    // false preserves the original icon-only rail and omits the collapse button.
    bool sidebarCollapsible = false;
    bool sidebarAutoCollapse = true;
    float sidebarExpandedWidth = 200.f; // LU; application-owned width, never squeezed by window ratios.
    float sidebarBreakpoint = 760.f;    // LU; auto-collapse also preserves the body's minimum allocation.
    // Fixed bottom button; labels are borrowed for this call and may be localized.
    std::string_view sidebarCollapseLabel = "Collapse", sidebarExpandLabel = "Expand";
    // Built-in compact brand row: logo + name when expanded, logo alone when collapsed.
    std::string_view brandText;
    NavigationIconSlot brandIconSlot; // Optional drawing-only logo; active is always false.
    // Overrides the whole built-in brand row. One call in a padded, clipped brand area.
    // Dimensions are usable LU; collapsed allows a compact logo. Cursor starts at top-left.
    std::function<void(Context &, float widthLU, float heightLU, bool collapsed)> brandSlot;
};
// Caller owns page selection and all business data. Callback draws exactly one selected page.
// Call inside Runtime::BeginFrame/FrameScope::End. The caller owns window and device submission.
void DrawMenu(Context &ui, const char *instanceId, std::span<const Page> pages, MenuState &state,
              const meldra::display::DisplayMetrics &display,
              const std::function<void(Context &, int)> &drawPage, const MenuOptions &options = {},
              const std::function<void(Context &)> &drawOverlays = {});
} // namespace violet_ui
```

## violet_ui/Layout.h

```cpp
#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/layout/DrawLayout.h>
#include <violet_ui/Context.h>
namespace violet_ui
{
// Local LU boxes; callback starts at child border. Border anchor composes an already placed child.
void DrawLayout(Context &ui, meldra::layout::Node &root, const meldra::layout::DrawChild &drawChild,
                meldra::layout::LayoutAnchor anchor = meldra::layout::LayoutAnchor::Margin);
} // namespace violet_ui
```

## violet_ui/containers/Card.h

```cpp
#pragma once
#include <functional>
#include <meldra/core/Types.h>
#include <meldra/layout/Layout.h>
#include <optional>
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct CardSlots
{
    std::function<void()> header;
    std::function<void()> body;
    std::function<void()> footer;
    // Optional pure CONTENT heights in LU at the allocated content width. Match drawing fonts/layout.
    // Required for each present section when measuring or using Auto height (except an explicitly
    // sized footer). Measurement may repeat; drawing callbacks run synchronously at most once.
    std::function<float(float)> measureHeader;
    std::function<float(float)> measureBody;
    std::function<float(float)> measureFooter;
};
struct CardOptions
{
    bool bodyScroll = true;
    // Entire footer block in LU, including its divider. Overrides measureFooter.
    // Without either, fixed/fill cards use the preceding frame's height (first frame: zero).
    // Width/content changes settle one frame later; DPI changes discard the cache.
    std::optional<float> footerHeight;
    // Border-box dimensions for Card(ui, id, slots, options), using the shared box-model semantics.
    // Default: fill available width, natural content height. Auto height can overflow its parent;
    // use a scrolling parent, or Fixed/Fill height for a bounded, independently scrolling body.
    meldra::layout::Dimension width = meldra::layout::Dimension::Fill();
    meldra::layout::Dimension height;
};
// Pure natural border-box size at an explicitly ALLOCATED outer width, including zero, in StyleScope.
// Does not read cursor/available space, update caches or draw. Options width/height are parent sizing
// rules and do not change this natural measurement. Padding/dividers/gaps/rails are included once.
// Width follows child pixel rounding; height rounds up to contain measured content.
meldra::geometry::Size MeasureCard(Context &ui, float width, const CardSlots &slots,
                                   const CardOptions &options = {});
// Resolve options.width/height in the current allocation, then draw the same Card component.
// Auto height requires pure section measures. Fixed/Fill also accept unmeasured drawing slots.
void Card(Context &ui, const char *id, const CardSlots &slots, const CardOptions &options = {});
// Explicit allocation adapter: sizeLU overrides options.width/height. Header/footer stay fixed;
// only body stretches/shrinks and scrolls on overflow. bodyScroll=false clips and forwards wheel.
// Fully clipped cards skip drawing; bodies below the native 4px minimum skip their child/callback.
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots);
void Card(Context &ui, const char *id, meldra::Vec2 sizeLU, const CardSlots &slots,
          const CardOptions &options);
// Empty title omits the header. Owns surface/padding/clipping; content supplies controls/layout.
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent);
void Card(Context &ui, const char *id, std::string_view title, meldra::Vec2 sizeLU,
          const std::function<void()> &drawContent, const CardOptions &options);
} // namespace violet_ui
```

## violet_ui/containers/Scrollbar.h

```cpp
#pragma once
#include <meldra/containers/Scrollbar.h>
#include <meldra/core/Types.h>
#include <violet_ui/Context.h>

namespace violet_ui
{
using ScrollbarVisibility = meldra::containers::ScrollbarVisibility;
using ScrollbarOptions = meldra::containers::ScrollbarOptions;
using ScrollbarResult = meldra::containers::ScrollbarResult;

// Thin product adapter: supplies VioletUI colors and instance identity only.
// Geometry, overlay painting, hover policy and input belong to UiRuntime's shared Scrollbar.
ScrollbarResult Scrollbar(Context &ui, const char *id, meldra::geometry::Size size,
                          const std::function<void()> &content, const ScrollbarOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/Collapse.h

```cpp
#pragma once
#include <vector>
#include <violet_ui/Context.h>
#include <violet_ui/components/CollapseItem.h>
namespace violet_ui
{
struct CollapseOptions
{
    bool disabled = false;
    bool accordion = false; // In this mode the caller must supply at most one expanded value.
};
// Expanded values belong to the caller. Unknown values are retained; opening in accordion mode replaces them.
bool Collapse(Context &ui, const char *id, std::span<const CollapseItem> items, std::vector<int> &expanded,
              const CollapseOptions &options = {});
} // namespace violet_ui
```

## violet_ui/components/CollapseItem.h

```cpp
#pragma once
#include <functional>
#include <string_view>
namespace violet_ui
{
// Borrowed synchronous slot; content is called only while its caller-owned value is expanded.
struct CollapseItem
{
    int value;
    const char *id;
    std::string_view label;
    std::function<void()> content;
    bool disabled = false;
};
} // namespace violet_ui
```
