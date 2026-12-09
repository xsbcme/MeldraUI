#pragma once
#include <violet_ui/Context.h>

namespace violet_ui::example
{
struct LayoutExamplesState
{
    bool movable = true, resizable = true, vertical = false;
    float previewWidth = 600;
    int gap = 12;
};
void DrawLayoutExamples(Context &ui, LayoutExamplesState &state);
} // namespace violet_ui::example
