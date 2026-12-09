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
#include <violet_ui/widgets/Checkbox.h>
namespace violet_ui
{
ControlSize MeasureCheckbox(Context &ui, std::string_view label)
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
bool Checkbox(Context &ui, const char *id, std::string_view label, bool &value,
              const CheckboxOptions &options)
{
    const auto &theme = style::Get(ui);
    if (!std::isfinite(options.width) || options.width < 0)
        throw std::invalid_argument("Checkbox width must be finite and nonnegative");
    const auto measured = MeasureCheckbox(ui, label);
    const float width =
        std::max(measured.minimum.width,
                 options.width > 0
                     ? options.width
                     : std::min(measured.preferred.width, ui.Scale().Lu(meldra::ui::flow::Available().x)));
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    const bool changed = widgets::Activate(ui.Scale().Px(width, measured.preferred.height), "##checkbox");
    if (changed)
        value = !value;
    if (!meldra::ui::interaction::Visible())
        return changed;
    const auto feedback = widgets::LastFeedback(ui);
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    const auto &s = ui.Scale();
    const float box = s.Px(theme.metrics.choiceBox);
    const meldra::Vec2 a{min.x, (min.y + max.y - box) / 2}, b{min.x + box, (min.y + max.y + box) / 2};
    auto draw = meldra::ui::paint::Current();
    const bool marked = value || options.indeterminate;
    auto color = style::Mix(marked ? theme.colors.selected : theme.colors.element,
                            marked ? theme.colors.selectedHovered : theme.colors.hovered, feedback.hover);
    if (feedback.held)
        color = marked ? theme.colors.selectedPressed : theme.colors.pressed;
    draw->AddRectFilled(a, b, style::Color(color), s.Px(theme.metrics.choiceRadius));
    if (theme.metrics.borderWidth > 0)
        draw->AddRect(a, b, style::Color(marked ? theme.colors.selectedBorder : theme.colors.border),
                      s.Px(theme.metrics.choiceRadius), s.Px(theme.metrics.borderWidth));
    if (options.indeterminate && theme.metrics.iconWidth > 0)
        draw->AddLine({a.x + box * (4.f / 18), a.y + box / 2}, {b.x - box * (4.f / 18), a.y + box / 2},
                      style::Color(theme.colors.onPrimary), s.Px(theme.metrics.iconWidth));
    else if (value && theme.metrics.iconWidth > 0)
    {
        draw->AddLine({a.x + box * (4.f / 18), a.y + box / 2},
                      {a.x + box * (8.f / 18), a.y + box * (13.f / 18)}, style::Color(theme.colors.onPrimary),
                      s.Px(theme.metrics.iconWidth));
        draw->AddLine({a.x + box * (8.f / 18), a.y + box * (13.f / 18)},
                      {a.x + box * (14.f / 18), a.y + box * (5.f / 18)}, style::Color(theme.colors.onPrimary),
                      s.Px(theme.metrics.iconWidth));
    }
    widgets::Caption(label, {b.x + s.Px(theme.metrics.choiceGap), min.y}, max, theme.colors.text, false);
    if (feedback.focusVisible)
        widgets::FocusOutline(ui, min, max, s.Px(theme.metrics.choiceRadius));
    return changed;
}
} // namespace violet_ui
