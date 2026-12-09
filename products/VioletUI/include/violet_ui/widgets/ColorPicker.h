#pragma once
#include <violet_ui/Context.h>
#include <violet_ui/widgets/ColorRgba.h>
#include <violet_ui/widgets/ControlSize.h>

namespace violet_ui
{
struct ColorPickerOptions
{
    bool disabled = false;
    bool alpha = true;     // False hides opacity editing and preserves the caller's alpha.
    bool readOnly = false; // Inspect all values; editing disabled without dimming the preview.
    ColorLanguage language = ColorLanguage::Chinese;
};
// Pure measurement in LU at the supplied width; 0 measures the product's preferred width.
ControlSize MeasureColorPicker(Context &ui, float width = 0, const ColorPickerOptions &options = {});
// Inline SV/hue, labeled opaque/actual-alpha previews, HEX, 0..255 channels and opacity slider.
// HEX accepts #RRGGBB (preserves alpha) or #RRGGBBAA (requires alpha=true).
// Text drafts commit on Enter/blur; invalid text never changes value. Escape restores a draft first.
// width is LU; 0 fills available content, respecting the minimum readable width.
// Requires finite components in 0..1. True only when the caller-owned color actually changes.
bool ColorPicker(Context &ui, const char *id, ColorRgba &value, float width = 0,
                 const ColorPickerOptions &options = {});
} // namespace violet_ui
