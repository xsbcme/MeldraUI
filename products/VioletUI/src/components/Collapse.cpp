#include "detail/DisabledScope.h"
#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "detail/ItemGapScope.h"
#include "detail/Selection.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/Caption.h"
#include "widgets/detail/Interaction.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/components/Collapse.h>
#include <violet_ui/widgets/Button.h>
namespace violet_ui
{
namespace
{
class ContentIndent
{
  public:
    explicit ContentIndent(float width) : width_(width)
    {
        meldra::ui::flow::Indent(width_);
    }
    ~ContentIndent()
    {
        meldra::ui::flow::Unindent(width_);
    }
    ContentIndent(const ContentIndent &) = delete;
    ContentIndent &operator=(const ContentIndent &) = delete;

  private:
    float width_;
};
} // namespace
bool Collapse(Context &ui, const char *id, std::span<const CollapseItem> items, std::vector<int> &expanded,
              const CollapseOptions &options)
{
    const auto &theme = style::Get(ui);
    detail::ValidateSelectionItems(items);
    if (options.accordion && expanded.size() > 1)
        throw std::invalid_argument("Accordion accepts at most one expanded value");
    detail::IdScope identity(ui, id);
    detail::DisabledScope disabled(options.disabled);
    detail::GroupScope outer;
    const auto &s = ui.Scale();
    const float itemGap = meldra::ui::appearance::Current().ItemSpacing.y;
    bool changed = false;
    for (const auto &item : items)
    {
        {
            detail::IdScope itemIdentity(ui, item.id);
            detail::DisabledScope itemDisabled(item.disabled);
            detail::GroupScope group;
            detail::ItemGapScope section(0);
            bool open = std::find(expanded.begin(), expanded.end(), item.value) != expanded.end();
            const float width =
                std::max(theme.metrics.buttonMinimumWidth, s.Lu(meldra::ui::flow::Available().x));
            if (widgets::Activate(s.Px(width, MeasureButton(ui, item.label).preferred.height), "##header"))
            {
                if (open)
                    std::erase(expanded, item.value);
                else
                {
                    if (options.accordion)
                        expanded.clear();
                    expanded.push_back(item.value);
                }
                open = !open;
                changed = true;
            }
            if (meldra::ui::interaction::Visible())
            {
                const auto feedback = widgets::LastFeedback(ui);
                const auto a = meldra::ui::flow::ItemMin(), b = meldra::ui::flow::ItemMax();
                auto draw = meldra::ui::paint::Current();
                auto color = style::Mix(theme.colors.element, theme.colors.hovered, feedback.hover);
                if (feedback.held)
                    color = theme.colors.pressed;
                draw->AddRectFilled(a, b, style::Color(color), s.Px(theme.metrics.collapseRadius));
                widgets::Caption(item.label, {a.x + s.Px(theme.metrics.collapseLabelInset), a.y},
                                 {b.x - s.Px(theme.metrics.collapseEndPadding), b.y}, theme.colors.text,
                                 false);
                const float t = detail::UiAccess::Animate(ui, meldra::ui::flow::Id("open"), open ? 1.f : 0.f);
                const meldra::Vec2 p{a.x + s.Px(theme.metrics.collapseIconInset), (a.y + b.y) / 2};
                const meldra::Vec2 c0{p.x + s.Px(-2 - 2 * t), p.y + s.Px(-4 + 2 * t)};
                const meldra::Vec2 c1{p.x + s.Px(2 - 2 * t), p.y + s.Px(2 * t)};
                const meldra::Vec2 c2{p.x + s.Px(-2 + 6 * t), p.y + s.Px(4 - 6 * t)};
                draw->AddLine(c0, c1, style::Color(theme.colors.muted), s.Px(theme.metrics.iconWidth));
                draw->AddLine(c1, c2, style::Color(theme.colors.muted), s.Px(theme.metrics.iconWidth));
                if (feedback.focusVisible)
                    widgets::FocusOutline(ui, a, b, s.Px(theme.metrics.collapseRadius));
            }
            if (open && item.content)
            {
                ContentIndent indent(s.Px(theme.metrics.collapseIndent));
                meldra::ui::flow::Reserve(s.Px(0, theme.metrics.collapseGap));
                {
                    detail::GroupScope content;
                    detail::ItemGapScope inner(itemGap);
                    item.content();
                }
                meldra::ui::flow::Reserve(s.Px(0, theme.metrics.collapseGap));
            }
        }
        if (meldra::ui::interaction::Visible() && theme.metrics.borderWidth > 0)
            meldra::ui::paint::Current()->AddRect(
                meldra::ui::flow::ItemMin(), meldra::ui::flow::ItemMax(), style::Color(theme.colors.border),
                s.Px(theme.metrics.collapseRadius), s.Px(theme.metrics.borderWidth));
    }
    return changed;
}
} // namespace violet_ui
