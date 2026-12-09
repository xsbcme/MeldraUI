#pragma once
#include <optional>
#include <span>
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ControlSize.h>
#include <violet_ui/widgets/FieldStatus.h>
namespace violet_ui
{
struct SelectOption
{
    int value;
    const char *id;
    std::string_view label;
    bool disabled = false;
};
struct SelectOptions
{
    std::string_view placeholder = "请选择";
    float maxHeight = 280;
    bool clearable = false, disabled = false, readOnly = false;
    FieldStatus status = FieldStatus::Default;
};
// Pure measurement; explicit available LU width. Readable minimum may overflow a tiny parent.
ControlSize MeasureSelect(Context &ui, float width, const SelectOptions &options = {});
// nullopt is empty; unknown values are preserved and display the placeholder. No model copy.
// Width=0 uses available LU width. True only when selection/clear changes the caller's value.
// Popup outer width matches the selection field; a separate clear button is excluded.
bool Select(Context &ui, const char *id, std::span<const SelectOption> items, std::optional<int> &selected,
            float width = 0, const SelectOptions &options = {});
} // namespace violet_ui
