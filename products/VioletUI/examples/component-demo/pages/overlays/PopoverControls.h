#pragma once
#include <violet_ui/widgets/ColorPicker.h>

namespace violet_ui::example
{
struct PopoverControlsState
{
    ColorRgba color{0.59f, 0.55f, 1, 0.75f};
    bool enabled = true, disabled = false;
    bool tooltips = true;
    int tooltipClicks = 0;
    int count = 0, changes = 0;
    float strength = 0.65f;
};
void DrawPopoverControls(Context &ui, PopoverControlsState &state);
} // namespace violet_ui::example
