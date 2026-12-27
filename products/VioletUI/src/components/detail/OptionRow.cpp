#include "OptionRow.h"
#include "detail/DisabledScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/Caption.h"
#include "widgets/detail/IconDrawing.h"
#include "widgets/detail/Interaction.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
namespace violet_ui::detail
{
bool OptionRow(Context &ui, const char *id, std::string_view label, bool selected, bool disabled,
               std::optional<IconName> icon, TextTone tone)
{
    const auto &m = style::Get(ui).metrics;
    const auto &s = ui.Scale();
    const auto color = widgets::ToneColor(ui, tone);
    if (icon)
        widgets::ValidateIcon(*icon);
    IdScope identity(ui, id);
    DisabledScope disabledScope(disabled);
    const float height =
        std::max({m.control, s.Lu(meldra::ui::flow::TextHeight()) + m.verticalPadding * 2, m.iconSize});
    const auto &colors = style::Get(ui).colors;
    meldra::ui::appearance::PushColor(meldra::ui::ColorRole::HeaderHovered,
                                      meldra::ui::Unpack(selected ? colors.selectedHovered : colors.hovered));
    meldra::ui::appearance::PushColor(meldra::ui::ColorRole::HeaderActive,
                                      meldra::ui::Unpack(selected ? colors.selectedPressed : colors.pressed));
    meldra::ui::appearance::PushColor(meldra::ui::ColorRole::NavCursor, meldra::ui::Vec4(0, 0, 0, 0));
    struct RestoreColors
    {
        ~RestoreColors()
        {
            meldra::ui::appearance::PopColor(3);
        }
    } restore;
    const bool activated = meldra::ui::interaction::Select("##option", selected,
                                                           {meldra::ui::flow::Available().x, s.Px(height)});
    if (!meldra::ui::interaction::Visible())
        return activated;
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    const float padding = s.Px(m.horizontalPadding), glyph = s.Px(m.iconSize);
    float left = min.x + padding, right = max.x - padding;
    if (icon)
    {
        widgets::DrawIcon(ui, *icon, {left + glyph / 2, (min.y + max.y) / 2}, glyph, color);
        left += glyph + padding;
    }
    if (selected)
    {
        widgets::DrawIcon(ui, IconName::Check, {right - glyph / 2, (min.y + max.y) / 2}, glyph,
                          style::Get(ui).colors.accent);
        right -= glyph + padding;
    }
    widgets::Caption(ui, label, {left, min.y}, {std::max(left, right), max.y}, color, false);
    if (meldra::ui::interaction::FocusVisible(ui.Runtime()))
        widgets::FocusOutline(ui, min, max, s.Px(m.elementRadius));
    return activated;
}
} // namespace violet_ui::detail
