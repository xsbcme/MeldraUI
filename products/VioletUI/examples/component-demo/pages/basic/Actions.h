#pragma once
#include <violet_ui/Context.h>

namespace violet_ui::example
{
struct ActionsState
{
    bool selected = false;
    int buttonClicks = 0, actions = 0;
};
void DrawActions(Context &ui, ActionsState &state);
} // namespace violet_ui::example
