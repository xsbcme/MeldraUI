#pragma once
#include <array>
#include <violet_ui/Context.h>

namespace violet_ui::example
{
struct NavigationState
{
    bool disabled = false, tabsDisabled = false, paneEnabled = true;
    int actionCount = 0, lastAction = 0, navigation = 1, tab = 1;
    float progress = .45f;
    std::array<char, 80> paneName{"Tab content"};
};
void DrawNavigation(Context &ui, NavigationState &state);
} // namespace violet_ui::example
