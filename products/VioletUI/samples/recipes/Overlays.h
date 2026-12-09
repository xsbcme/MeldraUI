#pragma once
#include <violet_ui/components/ColorField.h>
#include <violet_ui/components/ConfirmDialog.h>
#include <violet_ui/widgets/Button.h>
#include <violet_ui/widgets/ColorPicker.h>

namespace violet_ui_examples
{
struct OverlayState
{
    violet_ui::ColorRgba accent{0.6f, 0.5f, 1.f, 1.f};
    violet_ui::DialogState confirmation;
    bool applyRequested = false;
};

inline void DrawOverlayTriggers(violet_ui::Context &ui, OverlayState &state)
{
    namespace v = violet_ui;
    v::ColorField(ui, "accent", state.accent, 220,
                  {.label = "Accent color", .language = v::ColorLanguage::English});
    if (v::Button(ui, "confirm-trigger", "Apply changes", 160))
        state.confirmation.open = true;
    if (v::Button(ui, "message-trigger", "Show message", 160))
        ui.Messages().Info("The application owns all business data.");
}

// Call from DrawMenu's final overlay callback, after page content.
inline void DrawOverlays(violet_ui::Context &ui, OverlayState &state)
{
    namespace v = violet_ui;
    v::ConfirmDialogOptions options;
    options.actions.confirmText = "Apply";
    options.actions.cancelText = "Cancel";
    if (v::ConfirmDialog(ui, "apply-confirmation", "Apply changes?", "Review your settings before applying.",
                         state.confirmation, options) == v::DialogResult::Confirmed)
        state.applyRequested = true; // Consume/reset outside drawing; no saved business callback.
}
} // namespace violet_ui_examples
