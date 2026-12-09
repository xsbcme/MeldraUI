#include "Interaction.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <meldra/detail/Ui.h>
namespace violet_ui::widgets
{
Feedback LastFeedback(Context &ui)
{
    const bool hovered = meldra::ui::interaction::Hovered();
    // Leaving during mouse dragging releases the pressed visual, not native capture.
    return {detail::UiAccess::Animate(ui, meldra::ui::flow::Id("hover"), hovered ? 1.f : 0.f),
            meldra::ui::interaction::Active() && (hovered || !meldra::ui::interaction::PointerDown(0)),
            meldra::ui::interaction::FocusVisible(ui.Runtime())};
}
bool Activate(meldra::Vec2 size, const char *localId)
{
    // Product focus is drawn after its surface, so it cannot be covered by custom drawing.
    for (auto color : {meldra::ui::ColorRole::Button, meldra::ui::ColorRole::ButtonHovered,
                       meldra::ui::ColorRole::ButtonActive, meldra::ui::ColorRole::Border,
                       meldra::ui::ColorRole::NavCursor})
        meldra::ui::appearance::PushColor(color, meldra::ui::Vec4(0, 0, 0, 0));
    // Keep native button baseline, keyboard activation and disabled ownership; draw the skin separately.
    const bool result = meldra::ui::interaction::Activate(localId, size);
    meldra::ui::appearance::PopColor(5);
    return result;
}
void FocusOutline(Context &ui, meldra::Vec2 min, meldra::Vec2 max, float radius)
{
    const auto &theme = style::Get(ui);
    const float thickness = ui.Scale().Px(theme.metrics.focusWidth);
    if (thickness == 0)
        return;
    const float inset = thickness / 2;
    meldra::ui::paint::Current()->AddRect({min.x + inset, min.y + inset}, {max.x - inset, max.y - inset},
                                            style::Color(theme.colors.focus), radius, thickness);
}
} // namespace violet_ui::widgets
