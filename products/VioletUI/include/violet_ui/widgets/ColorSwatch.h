#pragma once
#include "ColorRgba.h"
#include "ControlSize.h"
#include <violet_ui/Context.h>

namespace violet_ui
{
enum class ColorSwatchMode
{
    Split, // Left: opaque RGB. Right: actual opacity over a checkerboard.
    Opaque,
    Alpha
};
struct ColorSwatchOptions
{
    ColorSwatchMode mode = ColorSwatchMode::Split;
    bool disabled = false;
};
// Pure measurement. Both dimensions are finite positive LU, never available-space sentinels.
ControlSize MeasureColorSwatch(Context &ui, float width, float height,
                               const ColorSwatchOptions &options = {});
// Display only; no input, ID, popup or business state. Finite normalized components required.
void ColorSwatch(Context &ui, const ColorRgba &value, float width, float height,
                 const ColorSwatchOptions &options = {});
} // namespace violet_ui
