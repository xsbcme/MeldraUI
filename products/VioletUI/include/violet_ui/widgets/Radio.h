#pragma once
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
struct RadioOptions
{
    bool disabled = false;
    float width = 0;
};
ControlSize MeasureRadio(Context &ui, std::string_view label);
// True only when an unselected option is activated. Caller owns the selection value.
bool Radio(Context &ui, const char *id, std::string_view label, bool selected,
           const RadioOptions &options = {});
} // namespace violet_ui
