#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/Layout.h>
#include <violet_ui/components/DialogActions.h>
#include <violet_ui/widgets/Button.h>
namespace violet_ui
{
namespace
{
namespace l = meldra::layout;
l::Node ActionsLayout(Context &ui, float width, const DialogActionsOptions &options)
{
    if (!std::isfinite(width) || width < 0 || width > 100000)
        throw std::invalid_argument("Invalid DialogActions width");
    l::Node row;
    row.kind = l::Kind::Row;
    row.spec.wrap = true;
    row.spec.justify = l::Justify::End;
    row.spec.align = l::Align::Center;
    row.spec.gap = style::Get(ui).metrics.itemGap;
    for (auto label : {options.cancelText, options.confirmText})
    {
        l::Node button;
        button.preferred = MeasureButton(ui, label).preferred;
        button.preferred.width = std::min(width, button.preferred.width);
        button.spec.width.shrink = 0;
        button.spec.height.shrink = 0;
        row.children.push_back(button);
    }
    row.children[0].visible = options.showCancel;
    return row;
}
} // namespace
meldra::layout::Size MeasureDialogActions(Context &ui, float width, const DialogActionsOptions &options)
{
    return l::Measure(ActionsLayout(ui, width, options), width);
}
DialogResult DialogActions(Context &ui, const char *id, const DialogActionsOptions &options)
{
    detail::IdScope identity(ui, id);
    const auto available = meldra::ui::flow::Available();
    const float width = std::max(0.f, ui.Scale().Lu(available.x));
    auto row = ActionsLayout(ui, width, options);
    row.preferred = l::Measure(row, width);
    row.spec.height.shrink = 0;
    l::Node column;
    column.kind = l::Kind::Column;
    column.spec.justify = l::Justify::Center;
    column.children.push_back(row);
    l::Arrange(column, {0, 0, width, std::max(row.preferred.height, ui.Scale().Lu(available.y))});
    auto result = DialogResult::None;
    DrawLayout(ui, column, [&](size_t, const l::Rect &, meldra::Vec2) {
        DrawLayout(
            ui, column.children[0],
            [&](size_t index, const l::Rect &rect, meldra::Vec2) {
                if (Button(ui, index == 0 ? "cancel" : "confirm",
                           index == 0 ? options.cancelText : options.confirmText,
                           {.width = rect.width,
                            .variant = index == 0 ? ButtonVariant::Secondary : ButtonVariant::Primary}))
                    result = index == 0 ? DialogResult::Cancelled : DialogResult::Confirmed;
            },
            meldra::layout::LayoutAnchor::Border);
    });
    return result;
}
} // namespace violet_ui
