#pragma once
#include <functional>
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
struct EmptyOptions
{
    std::string_view description = "暂无数据";
    IconName icon = IconName::Folder;
    float width = 0; // LU; 0 uses available width. Surface belongs to the parent.
};
struct EmptySlots
{
    // Borrowed; each runs at most once. Receives the full section width in LU.
    // Slots own their internal layout: use a centered Row for natural-width illustration/actions.
    std::function<void(float)> illustration, actions;
};
// Default illustration and each description line are horizontally centered; section gaps use Theme.
// Natural flow height only; the parent decides vertical placement, background and outer padding.
// Pure default content measurement, including the default icon minimum width.
// Custom slots supply natural height at drawing time and manage their own illustration minimum.
ControlSize MeasureEmpty(Context &ui, float width, const EmptyOptions &options = {});
void Empty(Context &ui, const char *id, const EmptyOptions &options = {}, const EmptySlots &slots = {});
} // namespace violet_ui
