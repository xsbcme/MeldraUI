#pragma once
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
struct AlertOptions
{
    TextTone tone = TextTone::Primary;
    float width = 0;
    bool showIcon = true, closable = false;
};
// Fixed padding/icon/close affordances set a readable minimum, which may exceed a tiny allocation.
ControlSize MeasureAlert(Context &ui, std::string_view title, std::string_view description, float width,
                         const AlertOptions &options = {});
// Persistent inline feedback. True on close activation; caller decides whether to draw next frame.
bool Alert(Context &ui, const char *id, std::string_view title, std::string_view description = {},
           const AlertOptions &options = {});
} // namespace violet_ui
