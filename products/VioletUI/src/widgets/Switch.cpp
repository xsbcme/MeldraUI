#include "detail/IdScope.h"
#include "detail/Interaction.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <violet_ui/widgets/Switch.h>
namespace violet_ui
{
ControlSize MeasureSwitch(Context &ui)
{
    const auto &theme = style::Get(ui);
    const meldra::geometry::Size size{theme.metrics.toggleWidth,
                                        std::max({theme.metrics.control, theme.metrics.toggleTrackHeight,
                                                  ui.Scale().Lu(meldra::ui::flow::FieldHeight())})};
    return {size, size};
}
bool Switch(Context &ui, const char *id, bool &value)
{
    const auto &theme = style::Get(ui);
    detail::IdScope scope(ui, id);
    const auto size = MeasureSwitch(ui).preferred;
    const bool pressed = widgets::Activate(ui.Scale().Px(size.width, size.height), "##toggle");
    if (pressed)
        value = !value;
    if (!meldra::ui::interaction::Visible())
        return pressed;
    const auto feedback = widgets::LastFeedback(ui);
    const float selected =
        detail::UiAccess::Animate(ui, meldra::ui::flow::Id("selected"), value ? 1.f : 0.f);
    auto color =
        style::Mix(style::Mix(theme.colors.element, theme.colors.accent, selected),
                   style::Mix(theme.colors.hovered, theme.colors.toggleHovered, selected), feedback.hover);
    if (feedback.held)
        color = style::Mix(theme.colors.pressed, theme.colors.togglePressed, selected);
    const auto &s = ui.Scale();
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    const float height = s.Px(theme.metrics.toggleTrackHeight), radius = height / 2;
    const float top = (min.y + max.y - height) / 2;
    auto draw = meldra::ui::paint::Current();
    draw->AddRectFilled({min.x, top}, {max.x, top + height}, style::Color(color), radius);
    draw->AddCircleFilled({min.x + radius + (max.x - min.x - height) * selected, top + radius},
                          s.Px(theme.metrics.toggleKnobRadius), style::Color(theme.colors.knob));
    if (feedback.focusVisible)
        widgets::FocusOutline(ui, min, max, radius);
    return pressed;
}
} // namespace violet_ui
