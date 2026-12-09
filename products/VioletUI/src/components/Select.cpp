#include "detail/DisabledScope.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/OptionRow.h"
#include "detail/Selection.h"
#include "state/ContextState.h"
#include "style/FieldState.h"
#include "widgets/detail/Caption.h"
#include "widgets/detail/IconDrawing.h"
#include "widgets/detail/Interaction.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/components/Popover.h>
#include <violet_ui/components/Select.h>
#include <violet_ui/widgets/IconButton.h>
#include <violet_ui/widgets/Text.h>
namespace violet_ui
{
ControlSize MeasureSelect(Context &ui, float width, const SelectOptions &o)
{
    if (!std::isfinite(width) || width < 0 || width > 100000 || !std::isfinite(o.maxHeight) ||
        o.maxHeight <= 0 || o.maxHeight > 100000)
        throw std::invalid_argument("Invalid Select dimensions");
    style::FieldColor(ui, o.status);
    const auto &m = style::Get(ui).metrics;
    const float clear = MeasureIconButton(ui).preferred.width;
    const float baseHeight =
        std::max({m.control, m.iconSize, ui.Scale().Lu(meldra::ui::flow::FieldHeight())});
    const float minimum = std::max(
        {baseHeight, m.iconSize + m.horizontalPadding * 2, m.popoverPadding * 2 + std::max(1.f, m.iconSize)});
    const bool showClear = o.clearable && width >= minimum + clear + m.itemGap;
    const float height = std::max(baseHeight, showClear ? clear : 0.f);
    return {{minimum, height}, {std::max(minimum, width), height}};
}
bool Select(Context &ui, const char *id, std::span<const SelectOption> items, std::optional<int> &selected,
            float width, const SelectOptions &o)
{
    detail::ValidateSelectionItems(items);
    auto measured = MeasureSelect(ui, width, o);
    if (width == 0)
        measured = MeasureSelect(ui, std::max(0.f, ui.Scale().Lu(meldra::ui::flow::Available().x)), o);
    const auto size = measured.preferred;
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    if (o.maxHeight <= t.metrics.popoverPadding * 2)
        throw std::invalid_argument("Select height must contain popup padding");
    const auto before = selected;
    const auto found = std::find_if(items.begin(), items.end(),
                                    [&](const auto &item) { return selected && *selected == item.value; });
    const auto label = found == items.end() ? o.placeholder : found->label;
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(o.disabled);
    detail::GroupScope group;
    style::FieldStateScope fieldStyle(ui, o.status);
    const float clearSide = MeasureIconButton(ui).preferred.width, gap = t.metrics.itemGap;
    const bool clear = o.clearable && size.width >= measured.minimum.width + clearSide + gap;
    const float triggerWidth = clear ? size.width - clearSide - gap : size.width;
    Popover(ui, "options",
            {.reference =
                 [&] {
                     detail::DisabledScope readOnly(o.readOnly);
                     const bool activated = widgets::Activate(s.Px(triggerWidth, size.height), "##trigger");
                     if (meldra::ui::interaction::Visible())
                     {
                         const auto feedback = widgets::LastFeedback(ui);
                         const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
                         auto draw = meldra::ui::paint::Current();
                         const float radius = s.Px(t.metrics.elementRadius),
                                     padding = s.Px(t.metrics.horizontalPadding),
                                     glyph = s.Px(t.metrics.iconSize);
                         const auto bg = meldra::ui::appearance::GetColor(
                             feedback.held        ? meldra::ui::ColorRole::FrameBgActive
                             : feedback.hover > 0 ? meldra::ui::ColorRole::FrameBgHovered
                                                  : meldra::ui::ColorRole::FrameBg);
                         draw->AddRectFilled(min, max, meldra::ui::appearance::ColorWithAlpha(bg), radius);
                         if (t.metrics.borderWidth > 0)
                             draw->AddRect(
                                 min, max,
                                 meldra::ui::appearance::ColorWithAlpha(meldra::ui::ColorRole::Border),
                                 radius, s.Px(t.metrics.borderWidth));
                         widgets::Caption(
                             label, {min.x + padding, min.y},
                             {std::max(min.x + padding, max.x - padding - glyph - padding), max.y},
                             found == items.end() ? t.colors.muted : t.colors.text, false);
                         widgets::DrawIcon(ui, IconName::ChevronDown,
                                           {max.x - padding - glyph / 2, (min.y + max.y) / 2}, glyph,
                                           t.colors.muted);
                         if (feedback.focusVisible)
                             widgets::FocusOutline(ui, min, max, radius);
                     }
                     return activated;
                 },
             .content =
                 [&](PopoverContext &popover) {
                     if (items.empty())
                         Text(ui, "暂无选项", {.tone = TextTone::Muted});
                     bool focused = false;
                     for (const auto &item : items)
                     {
                         const bool current = selected && *selected == item.value;
                         if (detail::OptionRow(ui, item.id, item.label, current, item.disabled))
                         {
                             selected = item.value;
                             popover.Close();
                         }
                         if (!item.disabled && (current || (!selected && !focused)))
                         {
                             meldra::ui::interaction::DefaultFocus();
                             focused = true;
                         }
                     }
                 }},
            {.width = triggerWidth, .maxHeight = o.maxHeight});
    if (clear)
    {
        meldra::ui::flow::Inline(0, s.Px(gap));
        if (IconButton(ui, "clear", IconName::Close, {.disabled = o.readOnly || !selected}))
            selected.reset();
    }
    return selected != before;
}
} // namespace violet_ui
