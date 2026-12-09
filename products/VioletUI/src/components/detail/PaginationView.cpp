#include "PaginationView.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/Caption.h"
#include "widgets/detail/Interaction.h"
#include <meldra/detail/Ui.h>
namespace violet_ui::detail
{
bool PaginationButton(Context &ui, const char *id, std::string_view label, PaginationGlyph glyph,
                      bool selected, bool background, meldra::Vec2 size)
{
    IdScope identity(ui, id);
    const bool pressed = widgets::Activate(size, "##page");
    if (!meldra::ui::interaction::Visible())
        return pressed;
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    const auto feedback = widgets::LastFeedback(ui);
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    const float radius = s.Px(t.metrics.paginationRadius);
    auto draw = meldra::ui::paint::Current();
    if (background || selected || feedback.hover > 0 || feedback.held)
    {
        const auto base = selected ? t.colors.selected : background ? t.colors.element : meldra::Color{};
        const auto color =
            feedback.held
                ? (selected ? t.colors.selectedPressed : t.colors.pressed)
                : style::Mix(base, selected ? t.colors.selectedHovered : t.colors.hovered, feedback.hover);
        draw->AddRectFilled(min, max, style::Color(color), radius);
    }
    const auto textColor = selected ? t.colors.onPrimary : t.colors.text;
    const float padding = s.Px(t.metrics.paginationPaddingX);
    const float iconSize = s.Px(t.metrics.font * .5f);
    const bool down = glyph == PaginationGlyph::Down;
    widgets::Caption(label, {min.x + padding, min.y},
                     {max.x - padding - (down ? iconSize + padding : 0), max.y}, textColor);
    const auto chevron = [&](meldra::Vec2 center, bool next) {
        if (t.metrics.iconWidth == 0)
            return;
        const float half = iconSize / 2;
        const float direction = next ? 1.f : -1.f;
        const meldra::Vec2 a{center.x - direction * half / 2, center.y - half};
        const meldra::Vec2 b{center.x + direction * half / 2, center.y};
        const meldra::Vec2 c{center.x - direction * half / 2, center.y + half};
        draw->AddLine(a, b, style::Color(textColor), s.Px(t.metrics.iconWidth));
        draw->AddLine(b, c, style::Color(textColor), s.Px(t.metrics.iconWidth));
    };
    const meldra::Vec2 center{(min.x + max.x) / 2, (min.y + max.y) / 2};
    if (glyph == PaginationGlyph::Previous || glyph == PaginationGlyph::Next)
        chevron(center, glyph == PaginationGlyph::Next);
    else if (glyph == PaginationGlyph::Backward || glyph == PaginationGlyph::Forward)
    {
        if (feedback.hover > .1f || feedback.focusVisible)
        {
            chevron({center.x - iconSize / 3, center.y}, glyph == PaginationGlyph::Forward);
            chevron({center.x + iconSize / 3, center.y}, glyph == PaginationGlyph::Forward);
        }
        else
            for (int i = -1; i <= 1; ++i)
                draw->AddCircleFilled({center.x + i * iconSize / 2, center.y}, s.Px(t.metrics.font / 14),
                                      style::Color(t.colors.muted));
    }
    else if (down && t.metrics.iconWidth > 0)
    {
        const float x = max.x - padding - iconSize / 2;
        draw->AddLine({x - iconSize / 2, center.y - iconSize / 4}, {x, center.y + iconSize / 4},
                      style::Color(textColor), s.Px(t.metrics.iconWidth));
        draw->AddLine({x, center.y + iconSize / 4}, {x + iconSize / 2, center.y - iconSize / 4},
                      style::Color(textColor), s.Px(t.metrics.iconWidth));
    }
    if (feedback.focusVisible)
        widgets::FocusOutline(ui, min, max, radius);
    return pressed;
}
} // namespace violet_ui::detail
