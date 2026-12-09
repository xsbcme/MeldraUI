#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/IconDrawing.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/Layout.h>
#include <violet_ui/components/Empty.h>
namespace violet_ui
{
namespace
{
class SectionSpacing
{
  public:
    explicit SectionSpacing(float gapPx)
    {
        auto spacing = meldra::ui::appearance::Current().ItemSpacing;
        spacing.y = gapPx;
        meldra::ui::appearance::Push(meldra::ui::ItemSpacing, spacing);
    }
    ~SectionSpacing()
    {
        meldra::ui::appearance::Pop();
    }
    SectionSpacing(const SectionSpacing &) = delete;
    SectionSpacing &operator=(const SectionSpacing &) = delete;
};
} // namespace
ControlSize MeasureEmpty(Context &ui, float width, const EmptyOptions &options)
{
    if (!std::isfinite(width) || width < 0 || width > 100000 || !std::isfinite(options.width) ||
        options.width < 0 || options.width > 100000)
        throw std::invalid_argument("Invalid Empty width");
    widgets::ValidateIcon(options.icon);
    const auto &m = style::Get(ui).metrics;
    const float minimum = m.iconSize * 2;
    width = std::max(width, minimum);
    const float h = m.iconSize * 2 + (options.description.empty()
                                          ? 0
                                          : m.feedbackGap + MeasureText(ui, options.description,
                                                                        {.layout = TextLayout::Wrap,
                                                                         .width = width,
                                                                         .widthMode = TextWidthMode::Fixed})
                                                                .preferred.height);
    return {{minimum, h}, {width, h}};
}
void Empty(Context &ui, const char *id, const EmptyOptions &options, const EmptySlots &slots)
{
    float width = options.width;
    MeasureEmpty(ui, width, options);
    if (width == 0)
        width = std::max(0.f, ui.Scale().Lu(meldra::ui::flow::Available().x));
    if (!slots.illustration)
        width = MeasureEmpty(ui, width, options).preferred.width;
    detail::IdScope identity(ui, id);
    const auto &m = style::Get(ui).metrics;
    detail::GroupScope group;
    SectionSpacing spacing(ui.Scale().Px(m.feedbackGap));
    if (slots.illustration)
    {
        {
            detail::IdScope illustration(ui, "illustration");
            slots.illustration(width);
        }
        if (!options.description.empty())
            Text(ui, options.description,
                 {.tone = TextTone::Muted,
                  .layout = TextLayout::Wrap,
                  .width = width,
                  .widthMode = TextWidthMode::Fixed,
                  .align = TextAlign::Center});
    }
    else
    {
        namespace l = meldra::layout;
        l::Node root;
        root.kind = l::Kind::Column;
        root.spec.gap = m.feedbackGap;
        l::Node row;
        row.kind = l::Kind::Row;
        row.spec.justify = l::Justify::Center;
        l::Node icon;
        icon.preferred = {m.iconSize * 2, m.iconSize * 2};
        icon.spec.width.shrink = 0;
        row.children.push_back(icon);
        l::Node description;
        description.visible = !options.description.empty();
        description.preferred = {
            width,
            MeasureText(ui, options.description,
                        {.layout = TextLayout::Wrap, .width = width, .widthMode = TextWidthMode::Fixed})
                .preferred.height};
        root.children = {row, description};
        l::Arrange(root, {0, 0, width, l::Measure(root, width).height});
        DrawLayout(ui, root, [&](size_t i, const l::Rect &, meldra::Vec2) {
            if (i == 0)
                DrawLayout(
                    ui, root.children[0],
                    [&](size_t, const l::Rect &, meldra::Vec2) {
                        Icon(ui, options.icon, {.size = m.iconSize * 2, .tone = TextTone::Muted});
                    },
                    meldra::layout::LayoutAnchor::Border);
            else
                Text(ui, options.description,
                     {.tone = TextTone::Muted,
                      .layout = TextLayout::Wrap,
                      .width = width,
                      .widthMode = TextWidthMode::Fixed,
                      .align = TextAlign::Center});
        });
    }
    if (slots.actions)
    {
        detail::IdScope actions(ui, "actions");
        slots.actions(width);
    }
}
} // namespace violet_ui
