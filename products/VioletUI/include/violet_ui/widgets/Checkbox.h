#pragma once
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
namespace violet_ui
{
struct CheckboxOptions
{
    bool disabled = false;
    bool indeterminate = false; // Visual only; caller derives this from its selection model.
    float width = 0;            // LU; 0 uses natural width, bounded by available content.
};
ControlSize MeasureCheckbox(Context &ui, std::string_view label);
// Release/keyboard activation toggles the caller-owned value. True on change.
bool Checkbox(Context &ui, const char *id, std::string_view label, bool &value,
              const CheckboxOptions &options = {});
} // namespace violet_ui
