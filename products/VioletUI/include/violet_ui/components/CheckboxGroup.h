#pragma once
#include <string_view>
#include <vector>
#include <violet_ui/widgets/Checkbox.h>
namespace violet_ui
{
struct CheckboxOption
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
struct CheckboxGroupOptions
{
    bool disabled = false;
    bool vertical = false;
    bool wrap = true;
    float gap = -1; // LU; -1 inherits Theme, 0 removes the gap.
};
ControlSize MeasureCheckboxGroup(Context &ui, std::span<const CheckboxOption> items, float width,
                                 const CheckboxGroupOptions &options = {});
// Unknown values are retained, allowing the caller to filter visible options without losing selection.
bool CheckboxGroup(Context &ui, const char *id, std::span<const CheckboxOption> items,
                   std::vector<int> &selected, const CheckboxGroupOptions &options = {});
} // namespace violet_ui
