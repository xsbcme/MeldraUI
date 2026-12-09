#pragma once
#include <string_view>
#include <violet_ui/widgets/Radio.h>
namespace violet_ui
{
struct RadioOption
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
struct RadioGroupOptions
{
    bool disabled = false;
    bool vertical = false;
    bool wrap = true;
    float gap = -1; // LU; -1 inherits Theme, 0 removes the gap.
};
ControlSize MeasureRadioGroup(Context &ui, std::span<const RadioOption> items, float width,
                              const RadioGroupOptions &options = {});
// An unknown selected value renders no selection; drawing never silently selects an option.
bool RadioGroup(Context &ui, const char *id, std::span<const RadioOption> items, int &selected,
                const RadioGroupOptions &options = {});
} // namespace violet_ui
