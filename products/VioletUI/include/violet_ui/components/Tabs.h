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
