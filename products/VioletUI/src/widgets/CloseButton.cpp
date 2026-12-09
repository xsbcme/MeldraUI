#include "detail/IdScope.h"
#include "detail/Interaction.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <meldra/detail/Ui.h>
#include <violet_ui/widgets/CloseButton.h>
namespace violet_ui
{
ControlSize MeasureCloseButton(Context &ui)
{
    const float size = style::Get(ui).metrics.closeButtonSize;
    return {{size, size}, {size, size}};
}
bool CloseButton(Context &ui, const char *id)
{
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    detail::IdScope identity(ui, id);
    const float size = s.Px(t.metrics.closeButtonSize);
    const bool pressed = widgets::Activate({size, size}, "##close");
    if (!meldra::ui::interaction::Visible())
        return pressed;
    const auto feedback = widgets::LastFeedback(ui);
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    auto draw = meldra::ui::paint::Current();
    const float radius = s.Px(t.metrics.closeButtonRadius);
    if (feedback.held || feedback.hover > 0)
        draw->AddRectFilled(
            min, max,
            style::Color(feedback.held ? t.colors.pressed : style::Mix(0, t.colors.hovered, feedback.hover)),
            radius);
    const meldra::Vec2 center{(min.x + max.x) / 2, (min.y + max.y) / 2};
    const float half = s.Px(t.metrics.closeButtonGlyph) / 2;
    const auto color = style::Color(style::Mix(t.colors.muted, t.colors.text, feedback.hover));
    if (t.metrics.iconWidth > 0)
    {
        draw->AddLine({center.x - half, center.y - half}, {center.x + half, center.y + half}, color,
                      s.Px(t.metrics.iconWidth));
        draw->AddLine({center.x + half, center.y - half}, {center.x - half, center.y + half}, color,
                      s.Px(t.metrics.iconWidth));
    }
    if (feedback.focusVisible)
        widgets::FocusOutline(ui, min, max, radius);
    return pressed;
}
} // namespace violet_ui
