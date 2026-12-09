#pragma once
#include "Icon.h"
namespace violet_ui
{
struct IconButtonOptions
{
    float size = 0; // LU; 0 inherits Theme. Glyph size is independent of the hit area.
    bool background = false;
    bool selected = false;
    bool disabled = false;
};
ControlSize MeasureIconButton(Context &ui, const IconButtonOptions &options = {});
// Activation only; caller composes Tooltip and decides the action.
bool IconButton(Context &ui, const char *id, IconName icon, const IconButtonOptions &options = {});
} // namespace violet_ui
