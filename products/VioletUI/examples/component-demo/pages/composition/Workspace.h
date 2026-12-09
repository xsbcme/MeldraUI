#pragma once
#include <array>
#include <violet_ui/Context.h>

namespace violet_ui::example
{
struct WorkspaceState
{
    std::array<char, 128> name{"Violet workspace"};
    bool enabled = true, notifications = false, preview = true;
    int samples = 64, limit = 120, tab = 0, applyCount = 0;
    float intensity = .65f, speed = 1.25f;
};
void DrawWorkspace(Context &ui, WorkspaceState &state);
} // namespace violet_ui::example
