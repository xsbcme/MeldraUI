#pragma once
#include "ControlSize.h"
#include "FieldStatus.h"
#include <string_view>
#include <violet_ui/Context.h>
#include <violet_ui/widgets/Icon.h>
namespace violet_ui
{
struct InputOptions
{
    std::string_view placeholder;
    bool readOnly = false, password = false, clearable = false, disabled = false;
    FieldStatus status = FieldStatus::Default;
    std::optional<IconName> prefixIcon; // Drawn inside the field before editable text.
};
struct InputResult
{
    bool changed = false;   // Actual buffer change, including native Escape restoration.
    bool submitted = false; // Enter; independent of changed. Read-only fields never submit.
    bool cleared = false;
};
ControlSize MeasureInput(Context &ui, float width, const InputOptions &options = {});
InputResult Input(Context &ui, const char *id, std::span<char> buffer, float width,
                  const InputOptions &options);
// Inside DrawMenu/StyleScope. Writable zero-terminated buffer; true on each edit.
bool Input(Context &ui, const char *id, std::span<char> buffer, float width);
} // namespace violet_ui
