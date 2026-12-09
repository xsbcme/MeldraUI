#pragma once
#include "ControlSize.h"
#include "FieldStatus.h"
#include <optional>
#include <violet_ui/Context.h>
namespace violet_ui
{
struct InputNumberOptions
{
    bool commitOnEnter = false; // Keep native edit text private; update the public value only on Enter.
    std::optional<double> minimum, maximum;
    double step = 0;   // 0 hides step buttons; integer overload requires integer bounds/step.
    int precision = 2; // Float display and committed rounding, 0..9.
    bool readOnly = false, disabled = false;
    FieldStatus status = FieldStatus::Default;
};
ControlSize MeasureInputNumber(Context &ui, float width, const InputNumberOptions &options = {});
// Inside DrawMenu/StyleScope. No stepping buttons; true when the caller-owned value changes.
bool InputNumber(Context &ui, const char *id, int &value, float width);
bool InputNumber(Context &ui, const char *id, float &value, float width);
bool InputNumber(Context &ui, const char *id, int &value, float width, const InputNumberOptions &options);
bool InputNumber(Context &ui, const char *id, float &value, float width, const InputNumberOptions &options);
} // namespace violet_ui
