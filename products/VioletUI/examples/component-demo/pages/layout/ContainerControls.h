#pragma once
#include <array>
#include <vector>
#include <violet_ui/Context.h>
namespace violet_ui::example
{
struct ContainerControlsState
{
    std::array<char, 128> composedName{"Card body"};
    int cardActionCount = 0;
    bool collapseDisabled = false, accordion = false, nestedChecked = false;
    float progress = .45f;
    std::vector<int> expanded{1, 2}, nestedExpanded{1};
    int rows = 14, clicks = 0;
    bool horizontal = true, clearance = false, custom = false;
    bool masonry = false, showMiddle = true;
};
void DrawContainerControls(Context &ui, ContainerControlsState &state);
} // namespace violet_ui::example
