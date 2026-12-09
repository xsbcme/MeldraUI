#pragma once
#include <violet_ui/widgets/ColorPicker.h>

namespace violet_ui::example
{
struct ColorControlsState
{
    ColorRgba color{0.59f, 0.55f, 1, 0.75f};
    ColorRgba rgb{0.25f, 0.8f, 0.65f, 0.35f};
    ColorRgba locked{0.9f, 0.45f, 0.55f, 0.5f};
    ColorRgba formColor{0.4f, 0.65f, 1, 1};
    bool disabled = false, formDisabled = false;
    int changes = 0;
};
void DrawColorControls(Context &ui, ColorControlsState &state);
} // namespace violet_ui::example
