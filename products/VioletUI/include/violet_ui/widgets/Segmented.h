#pragma once
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
struct SegmentedItem
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
struct SegmentedOptions
{
    bool disabled = false;
    bool vertical = false; // Horizontal automatically becomes vertical when labels cannot fit.
};
ControlSize MeasureSegmented(Context &ui, std::span<const SegmentedItem> items, float width,
                             const SegmentedOptions &options = {});
// width is LU; 0 fills available content. Does not own pages or silently select an unknown value.
bool Segmented(Context &ui, const char *id, std::span<const SegmentedItem> items, int &selected,
               float width = 0, const SegmentedOptions &options = {});
} // namespace violet_ui
