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
