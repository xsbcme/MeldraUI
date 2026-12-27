#include "detail/DisabledScope.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/Selection.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/Caption.h"
#include "widgets/detail/IconDrawing.h"
#include "widgets/detail/Interaction.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <vector>
#include <violet_ui/Layout.h>
#include <violet_ui/components/NavigationMenu.h>
#include <violet_ui/widgets/Tooltip.h>
namespace violet_ui
{
namespace
{
float LeadingInset(const style::Metrics &m, const NavigationMenuOptions &options)
{
    return !options.horizontal && m.navigationMarkerWidth > 0
               ? std::max(m.horizontalPadding,
                          m.navigationMarkerInset + m.navigationMarkerWidth + m.horizontalPadding)
               : m.horizontalPadding;
}
meldra::layout::Node Layout(Context &ui, std::span<const NavigationItem> items, float width,
                            const NavigationMenuOptions &o)
{
    detail::ValidateSelectionItems(items);
    if (!std::isfinite(o.gap) || (o.gap < 0 && o.gap != -1))
        throw std::invalid_argument("Invalid navigation gap");
    const auto &m = style::Get(ui).metrics;
    const float leading = LeadingInset(m, o);
    std::vector<ControlSize> sizes;
    float minimumWidth = 0;
    for (const auto &item : items)
    {
        if (item.icon && !item.iconSlot)
            widgets::ValidateIcon(*item.icon);
        const bool hasIcon = item.icon.has_value() || static_cast<bool>(item.iconSlot);
        const float height =
            std::max({m.navigationItem, hasIcon ? m.iconSize : 0.f,
                      ui.Scale().Lu(meldra::ui::flow::TextHeight()) + m.verticalPadding * 2});
        const float iconMinimum = std::max(height, m.iconSize + 2 * leading);
        const float natural =
            o.iconOnly ? iconMinimum
                       : MeasureText(ui, item.label, {.layout = TextLayout::SingleLine}).preferred.width +
                             leading + m.horizontalPadding + (hasIcon ? m.iconSize + m.horizontalPadding : 0);
        const float w = o.horizontal ? natural : o.iconOnly ? std::min(width, height) : width;
        const float minimum =
            o.iconOnly ? iconMinimum
                       : leading + m.horizontalPadding + (hasIcon ? m.iconSize + m.horizontalPadding : 0);
        minimumWidth = std::max(minimumWidth, minimum);
        sizes.push_back({{minimum, height}, {w, height}});
    }
    width = std::max(width, minimumWidth);
    if (!o.horizontal && !o.iconOnly)
        for (auto &size : sizes)
            size.preferred.width = width;
    auto root = detail::ChoiceLayout(sizes, width, !o.horizontal, o.horizontal,
                                     o.gap == -1 ? m.navigationGap : o.gap);
    root.spec.align = meldra::layout::Align::Center;
    root.spec.width.min = minimumWidth;
    meldra::layout::Arrange(root, {0, 0, width, root.box.border.height});
    return root;
}
} // namespace
ControlSize MeasureNavigationMenu(Context &ui, std::span<const NavigationItem> items, float width,
                                  const NavigationMenuOptions &options)
{
    const auto root = Layout(ui, items, width, options);
    return {{root.spec.width.min, root.box.border.height}, {root.box.border.width, root.box.border.height}};
}
bool NavigationMenu(Context &ui, const char *id, std::span<const NavigationItem> items, int &selected,
                    float width, const NavigationMenuOptions &options)
{
    if (!std::isfinite(width) || width < 0)
        throw std::invalid_argument("Invalid navigation width");
    auto root =
        Layout(ui, items, width == 0 ? std::max(0.f, ui.Scale().Lu(meldra::ui::flow::Available().x)) : width,
               options);
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    detail::GroupScope group;
    const int before = selected;
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    DrawLayout(ui, root, [&](size_t i, const auto &, meldra::Vec2 size) {
        const auto &item = items[i];
        detail::IdScope key(ui, item.id);
        detail::DisabledScope itemDisabled(item.disabled);
        if (widgets::Activate(size, "##item"))
            selected = item.value;
        bool truncated = false;
        if (meldra::ui::interaction::Visible())
        {
            const auto feedback = widgets::LastFeedback(ui);
            const auto a = meldra::ui::flow::ItemMin(), b = meldra::ui::flow::ItemMax();
            const bool active = selected == item.value;
            const float radius = s.Px(t.metrics.navigationRadius);
            meldra::ui::paint::Current()->AddRectFilled(
                a, b,
                style::Color(feedback.held
                                 ? t.colors.navigationPressed
                                 : style::Mix(active ? t.colors.navigationSelected : meldra::Color{},
                                              t.colors.navigationHovered, feedback.hover)),
                radius);
            const auto color = active ? t.colors.accent : t.colors.muted;
            float left = a.x + s.Px(LeadingInset(t.metrics, options));
            if (item.icon || item.iconSlot)
            {
                const float glyph = s.Px(t.metrics.iconSize);
                const float glyphLeft = options.iconOnly ? (a.x + b.x - glyph) / 2 : left;
                const float glyphTop = (a.y + b.y - glyph) / 2;
                if (item.iconSlot)
                {
                    auto canvas = meldra::ui::paint::Current();
                    canvas.PushClipRect({glyphLeft, glyphTop}, {glyphLeft + glyph, glyphTop + glyph});
                    struct RestoreClip
                    {
                        meldra::graphics::Canvas &canvas;
                        ~RestoreClip()
                        {
                            canvas.PopClipRect();
                        }
                    } restore{canvas};
                    item.iconSlot(canvas, {glyphLeft, glyphTop, glyph, glyph}, style::Color(color), active);
                }
                else
                    widgets::DrawIcon(ui, *item.icon, {glyphLeft + glyph / 2, (a.y + b.y) / 2}, glyph, color);
                left += glyph + s.Px(t.metrics.horizontalPadding);
            }
            if (!options.iconOnly)
            {
                truncated = MeasureText(ui, item.label, {.layout = TextLayout::SingleLine}).preferred.width >
                            s.Lu(std::max(0.f, b.x - s.Px(t.metrics.horizontalPadding) - left));
                widgets::Caption(item.label, {left, a.y}, {b.x - s.Px(t.metrics.horizontalPadding), b.y},
                                 color, false);
            }
            if (active && !options.horizontal && t.metrics.navigationMarkerWidth > 0)
            {
                const float x = a.x + s.Px(t.metrics.navigationMarkerInset);
                const float marker = s.Px(t.metrics.navigationMarkerHeight);
                meldra::ui::paint::Current()->AddRectFilled(
                    {x, (a.y + b.y - marker) / 2},
                    {x + s.Px(t.metrics.navigationMarkerWidth), (a.y + b.y + marker) / 2},
                    style::Color(t.colors.accent), s.Px(t.metrics.navigationMarkerWidth / 2));
            }
            if (feedback.focusVisible)
                widgets::FocusOutline(ui, a, b, radius);
        }
        if (options.iconOnly || truncated)
            Tooltip(ui, "label", item.label);
    });
    return selected != before;
}
void NavigationGroup(Context &ui, const char *id, std::string_view label,
                     const std::function<void()> &content, bool disabled)
{
    if (!content)
        throw std::invalid_argument("NavigationGroup needs content");
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabledScope(disabled);
    detail::GroupScope group;
    if (!label.empty())
        Text(ui, label, {.tone = TextTone::Muted, .layout = TextLayout::Wrap});
    content();
}
} // namespace violet_ui
