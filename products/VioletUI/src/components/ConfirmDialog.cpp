#include "style/Style.h"
#include <algorithm>
#include <violet_ui/components/ConfirmDialog.h>
#include <violet_ui/widgets/Text.h>
namespace violet_ui
{
DialogResult ConfirmDialog(Context &ui, const char *id, std::string_view title, std::string_view message,
                           DialogState &state, const ConfirmDialogOptions &options)
{
    const auto &t = style::Get(ui);
    auto dialog = options.dialog;
    const float padding = dialog.padding == -1 ? t.metrics.dialogPadding : dialog.padding;
    const float width =
        std::max(0.f, std::min(dialog.width, ui.MenuBounds().width / ui.Scale().Factor()) - padding * 2);
    if (dialog.footerHeight == -1)
        dialog.footerHeight =
            std::max(t.metrics.dialogFooter, MeasureDialogActions(ui, width, options.actions).height);
    const bool wasOpen = state.open;
    auto result = DialogResult::None;
    Dialog(ui, id, title, state,
           {.content = [&](DialogContext &) { Text(ui, message, {.layout = TextLayout::Wrap}); },
            .footer =
                [&](DialogContext &scope) {
                    result = DialogActions(ui, "actions", options.actions);
                    if (result != DialogResult::None)
                        scope.Close();
                }},
           dialog);
    if (wasOpen && !state.open && result == DialogResult::None)
        return DialogResult::Dismissed;
    return result;
}
} // namespace violet_ui
