#pragma once
#include <violet_ui/Context.h>

namespace violet_ui::example
{
struct StatusState
{
    bool loading = true, blocking = true, alert = true;
    int actions = 0;
    float progress = .45f;
};
void DrawStatus(Context &ui, StatusState &state);
} // namespace violet_ui::example
