#pragma once
#include <string_view>
#include <violet_ui/widgets/ColorPicker.h>
#include <violet_ui/widgets/FieldStatus.h>

namespace violet_ui
{
struct ColorFieldOptions
{
    bool disabled = false;
    bool readOnly = false; // Opens an inspection popup; cannot edit.
    bool alpha = true;     // Editing policy only: previews always show actual opacity.
    bool showHex = true;   // Hidden automatically when the closed field is too narrow.
    FieldStatus status = FieldStatus::Default;
    std::string_view label; // Popup heading; empty uses the localized default.
    ColorLanguage language = ColorLanguage::Chinese;
    float popupWidth = 350, popupMaxHeight = 640; // LU, including Popover padding.
};
// Pure measurement of the CLOSED field only. Width 0 measures a preferred width of 220 LU.
ControlSize MeasureColorField(Context &ui, float width = 0, const ColorFieldOptions &options = {});
// Width 0 fills available content; minimum width preserves swatch, opacity and open affordance.
// Caller owns value. True only on actual accepted edits; closing never rolls back accepted values.
// Disabled (including ancestor Form) cannot open. Read-only can inspect. Stable id required.
bool ColorField(Context &ui, const char *id, ColorRgba &value, float width = 0,
                const ColorFieldOptions &options = {});
} // namespace violet_ui
