#include "detail/DisabledScope.h"
#include "detail/IconDrawing.h"
#include "detail/IdScope.h"
#include "detail/Interaction.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/widgets/IconButton.h>
namespace violet_ui
{
ControlSize MeasureIconButton(Context &ui, const IconButtonOptions &options)
{
    if (!std::isfinite(options.size) || options.size < 0 || options.size > 100000)
        throw std::invalid_argument("Invalid icon button size");
    const auto &m = style::Get(ui).metrics;
    const float size = std::max(options.size == 0 ? m.iconButtonSize : options.size, m.iconSize);
    return {{size, size}, {size, size}};
}
bool IconButton(Context &ui, const char *id, IconName icon, const IconButtonOptions &options)
{
    widgets::ValidateIcon(icon);
    const auto size = MeasureIconButton(ui, options).preferred;
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    const float side = ui.Scale().Px(size.width);
    const bool activated = widgets::Activate({side, side}, "##button");
    if (!meldra::ui::interaction::Visible())
        return activated;
    const auto feedback = widgets::LastFeedback(ui);
    const auto &t = style::Get(ui);
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    const float radius = ui.Scale().Px(t.metrics.buttonRadius);
    if (options.background || options.selected || feedback.hover > 0 || feedback.held)
        meldra::ui::paint::Current()->AddRectFilled(
            min, max,
            style::Color(feedback.held
                             ? (options.selected ? t.colors.selectedPressed : t.colors.pressed)
                             : style::Mix(options.selected
                                              ? t.colors.selected
                                              : (options.background ? t.colors.element : meldra::Color{}),
                                          options.selected ? t.colors.selectedHovered : t.colors.hovered,
                                          feedback.hover)),
            radius);
    widgets::DrawIcon(ui, icon, {(min.x + max.x) / 2, (min.y + max.y) / 2}, ui.Scale().Px(t.metrics.iconSize),
                      options.selected ? t.colors.accent : t.colors.text);
    if (feedback.focusVisible)
        widgets::FocusOutline(ui, min, max, radius);
    return activated;
}
} // namespace violet_ui
