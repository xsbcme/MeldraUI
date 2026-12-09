#include "detail/GroupScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Status.h"
#include "widgets/detail/IconDrawing.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/Layout.h>
#include <violet_ui/components/Alert.h>
#include <violet_ui/widgets/CloseButton.h>
namespace violet_ui
{
namespace
{
float MinimumWidth(Context &ui, const AlertOptions &o)
{
    const auto &m = style::Get(ui).metrics;
    return 2 * m.feedbackPadding + (o.closable ? MeasureCloseButton(ui).preferred.width : 0) +
           (o.showIcon ? m.iconSize : 0) + m.feedbackGap * (o.closable + o.showIcon);
}
meldra::layout::Node Layout(Context &ui, std::string_view title, std::string_view description, float width,
                              const AlertOptions &o)
{
    if (!std::isfinite(width) || width < 0 || width > 100000 || !std::isfinite(o.width) || o.width < 0 ||
        o.width > 100000)
        throw std::invalid_argument("Invalid Alert width");
    widgets::ToneColor(ui, o.tone);
    namespace l = meldra::layout;
    const auto &m = style::Get(ui).metrics;
    width = std::max(width, MinimumWidth(ui, o));
    l::Node row;
    row.kind = l::Kind::Row;
    row.spec.gap = m.feedbackGap;
    row.spec.align = l::Align::Start;
    row.spec.box.padding = {m.feedbackPadding, m.feedbackPadding, m.feedbackPadding, m.feedbackPadding};
    const float close = o.closable ? MeasureCloseButton(ui).preferred.width : 0;
    const float icon = o.showIcon ? m.iconSize : 0;
    const float textWidth = std::max(0.f, width - 2 * m.feedbackPadding - close - icon -
                                              m.feedbackGap * (o.closable + o.showIcon));
    l::Node a, b, c;
    a.visible = o.showIcon;
    a.preferred = {icon, icon};
    a.spec.width.shrink = 0;
    b.kind = l::Kind::Column;
    b.spec.width = l::Dimension::Fixed(textWidth);
    b.spec.gap = m.feedbackGap;
    for (auto text : {title, description})
    {
        l::Node n;
        n.visible = !text.empty();
        n.preferred = {
            textWidth,
            MeasureText(ui, text,
                        {.layout = TextLayout::Wrap, .width = textWidth, .widthMode = TextWidthMode::Fixed})
                .preferred.height};
        b.children.push_back(n);
    }
    c.visible = o.closable;
    c.preferred = {close, close};
    c.spec.width.shrink = 0;
    row.children = {a, b, c};
    l::Arrange(row, {0, 0, width, l::Measure(row, width).height});
    return row;
}
} // namespace
ControlSize MeasureAlert(Context &ui, std::string_view title, std::string_view description, float width,
                         const AlertOptions &options)
{
    const auto root = Layout(ui, title, description, width, options);
    return {{MinimumWidth(ui, options), root.box.border.height},
            {root.box.border.width, root.box.border.height}};
}
bool Alert(Context &ui, const char *id, std::string_view title, std::string_view description,
           const AlertOptions &options)
{
    auto root = Layout(ui, title, description, options.width, options);
    if (options.width == 0)
        root = Layout(ui, title, description, std::max(0.f, ui.Scale().Lu(meldra::ui::flow::Available().x)),
                      options);
    detail::IdScope identity(ui, id);
    detail::GroupScope group;
    const auto &t = style::Get(ui);
    const auto p = meldra::ui::flow::Cursor();
    const auto &colors = style::Status(ui, options.tone);
    const auto bounds = ui.Scale().Px(root.box.border.width, root.box.border.height);
    meldra::ui::paint::Current()->AddRectFilled(p, {p.x + bounds.x, p.y + bounds.y},
                                                  style::Color(colors.surface),
                                                  ui.Scale().Px(t.metrics.feedbackRadius));
    bool closed = false;
    DrawLayout(ui, root, [&](size_t index, const auto &, meldra::Vec2) {
        if (index == 0)
            Icon(ui,
                 options.tone == TextTone::Success   ? IconName::Check
                 : options.tone == TextTone::Warning ? IconName::Warning
                 : options.tone == TextTone::Danger  ? IconName::Error
                                                     : IconName::Info,
                 {.tone = options.tone});
        else if (index == 2)
            closed = CloseButton(ui, "close");
        else
            DrawLayout(
                ui, root.children[1],
                [&](size_t text, const auto &r, meldra::Vec2) {
                    Text(ui, text == 0 ? title : description,
                         {.tone = text == 0 ? options.tone : TextTone::Muted,
                          .layout = TextLayout::Wrap,
                          .width = r.width,
                          .widthMode = TextWidthMode::Fixed});
                },
                meldra::layout::LayoutAnchor::Border);
    });
    return closed;
}
} // namespace violet_ui
