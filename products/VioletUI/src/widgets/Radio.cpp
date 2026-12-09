#include "detail/Caption.h"
#include "detail/DisabledScope.h"
#include "detail/IdScope.h"
#include "detail/Interaction.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/widgets/Radio.h>
namespace violet_ui
{
ControlSize MeasureRadio(Context &ui, std::string_view label)
{
    const auto &theme = style::Get(ui);
    label = widgets::FirstLine(label);
    const float textWidth =
        label.empty()
            ? 0
            : ui.Scale().Lu(meldra::ui::flow::MeasureText(label.data(), label.data() + label.size()).x);
    const float height =
        std::max({theme.metrics.control, theme.metrics.choiceBox,
                  ui.Scale().Lu(meldra::ui::flow::FontSize()) + 2 * theme.metrics.choicePaddingY});
    return {{theme.metrics.choiceBox, height},
            {theme.metrics.choiceBox + (label.empty() ? 0 : theme.metrics.choiceGap + textWidth), height}};
}
bool Radio(Context &ui, const char *id, std::string_view label, bool selected, const RadioOptions &options)
{
    const auto &theme = style::Get(ui);
    if (!std::isfinite(options.width) || options.width < 0)
        throw std::invalid_argument("Radio width must be finite and nonnegative");
    const auto measured = MeasureRadio(ui, label);
    const float width =
        std::max(measured.minimum.width,
                 options.width > 0
                     ? options.width
                     : std::min(measured.preferred.width, ui.Scale().Lu(meldra::ui::flow::Available().x)));
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    const bool activated = widgets::Activate(ui.Scale().Px(width, measured.preferred.height), "##radio");
    if (!meldra::ui::interaction::Visible())
        return activated && !selected;
    const auto feedback = widgets::LastFeedback(ui);
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    const auto &s = ui.Scale();
    const float radius = s.Px(theme.metrics.choiceBox) / 2;
    const meldra::Vec2 center{min.x + radius, (min.y + max.y) / 2};
    auto draw = meldra::ui::paint::Current();
    auto color = style::Mix(selected ? theme.colors.selected : theme.colors.element,
                            (selected ? theme.colors.selectedHovered : theme.colors.hovered), feedback.hover);
    if (feedback.held)
        color = selected ? theme.colors.selectedPressed : theme.colors.pressed;
    draw->AddCircleFilled(center, radius, style::Color(color));
    if (theme.metrics.borderWidth > 0)
        draw->AddCircle(center, radius - s.Px(theme.metrics.borderWidth / 2),
                        style::Color(selected ? theme.colors.selectedBorder : theme.colors.border), 0,
                        s.Px(theme.metrics.borderWidth));
    if (selected)
        draw->AddCircleFilled(center, radius * (4.f / 9), style::Color(theme.colors.accent));
    widgets::Caption(label, {min.x + radius * 2 + s.Px(theme.metrics.choiceGap), min.y}, max,
                     theme.colors.text, false);
    if (feedback.focusVisible)
        widgets::FocusOutline(ui, min, max, s.Px(theme.metrics.choiceRadius));
    return activated && !selected;
}
} // namespace violet_ui
