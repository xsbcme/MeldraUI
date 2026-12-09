#pragma once
#include <optional>
#include <vector>
#include <violet_ui/Context.h>

namespace violet_ui::example
{
struct SelectionState
{

    bool disabled = false, checked = false, checkedDisabled = true;
    bool vertical = false;
    std::vector<int> checkedValues{1};
    int radio = 1, groupRadio = 2, segment = 1, verticalSegment = 2;
    int changes = 0;
    bool off = false, on = true, disabledOff = false, disabledOn = true, readOnly = false;
    int edits = 0;
    std::optional<int> selected;
};
void DrawSelection(Context &ui, SelectionState &state);
} // namespace violet_ui::example
