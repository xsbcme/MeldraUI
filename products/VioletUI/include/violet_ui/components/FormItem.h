#pragma once
#include "Form.h"
#include <functional>
#include <optional>
#include <string_view>
#include <violet_ui/widgets/ControlSize.h>
#include <violet_ui/widgets/FieldStatus.h>
namespace violet_ui
{
struct FormItemOptions
{
    float contentHeight = 0; // LU; positive overrides measure; 0 uses measure or the native field height.
    std::optional<LabelPosition> labelPosition;
    std::optional<float> labelWidth;
    bool disabled = false;
    bool required = false; // Marker only; validation remains with the caller.
    FieldStatus status = FieldStatus::Default;
    std::string_view help, message; // message overrides help; borrowed for this call only.
};
struct FormItemSlots
{
    std::function<void(float contentWidth)> content;
    // Optional pure measurement at the actual allocated LU width, once before content.
    // Only preferred.height is used. Never draw controls or change caller data here.
    std::function<ControlSize(float contentWidth)> measure;
};
// Optional wrapped label and default content slot. Content runs once and may combine controls.
// Inherits Form defaults; item label options override them. Disabled Form always disables descendants.
// No binding, validation registry, label-to-input focus inference or implicit whole-item click.
void FormItem(FormContext &form, const char *id, std::string_view label,
              const std::function<void(float contentWidth)> &content, const FormItemOptions &options = {});
void FormItem(FormContext &form, const char *id, std::string_view label, const FormItemSlots &slots,
              const FormItemOptions &options = {});
} // namespace violet_ui
