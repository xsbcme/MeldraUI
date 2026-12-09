#pragma once
#include "ControlSize.h"
#include <string_view>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class ButtonVariant
{
    Secondary,
    Primary
};
struct ButtonOptions
{
    float width = 100; // Logical units; 0 uses measured preferred width. Positive widths respect minimum.
    ButtonVariant variant = ButtonVariant::Secondary;
    bool selected = false; // Caller-owned state, independent of emphasis and activation.
};
// Pure measurement in DrawMenu/StyleScope: no item submission or state change.
ControlSize MeasureButton(Context &ui, std::string_view text);
// Stable ID is independent of text. True on release inside or native keyboard activation.
bool Button(Context &ui, const char *id, std::string_view text, const ButtonOptions &options);
// Convenience form; primary affects emphasis only. Selection uses ButtonOptions.
bool Button(Context &ui, const char *id, std::string_view text, float width = 100, bool primary = false);
} // namespace violet_ui
