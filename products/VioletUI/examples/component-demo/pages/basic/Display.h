#pragma once
#include <violet_ui/Context.h>

namespace violet_ui::example
{
struct DisplayState
{
    int messages = 3, messageActions = 0;
    bool badgeDot = false;
};
void DrawDisplay(Context &ui, DisplayState &state);
} // namespace violet_ui::example
