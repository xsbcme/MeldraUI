#include "detail/Caption.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Status.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <violet_ui/widgets/Tag.h>
namespace violet_ui
{
void Tag(Context &ui, const char *id, std::string_view label, const TagOptions &options)
{
    const auto &theme = style::Get(ui);
    detail::IdScope identity(ui, id);
    label = widgets::FirstLine(label);
    const auto &s = ui.Scale();
    const float textWidth =
        label.empty() ? 0 : meldra::ui::flow::MeasureText(label.data(), label.data() + label.size()).x;
    const float width =
        std::max(s.Px(theme.metrics.tagMinimumWidth),
                 std::min(textWidth + s.Px(2 * theme.metrics.tagPaddingX), meldra::ui::flow::Available().x));
    meldra::ui::flow::Reserve(
        {width, std::max(s.Px(theme.metrics.tagHeight),
                         meldra::ui::flow::FontSize() + s.Px(2 * theme.metrics.tagPaddingY))});
    if (!meldra::ui::interaction::Visible())
        return;
    meldra::Color tone = theme.colors.muted;
    TextTone status = TextTone::Muted;
    switch (options.tone)
    {
    case TagTone::Primary:
        tone = theme.colors.accent;
        status = TextTone::Primary;
        break;
    case TagTone::Success:
        tone = theme.colors.success;
        status = TextTone::Success;
        break;
    case TagTone::Warning:
        tone = theme.colors.warning;
        status = TextTone::Warning;
        break;
    case TagTone::Danger:
        tone = theme.colors.error;
        status = TextTone::Danger;
        break;
    default:
        break;
    }
    const auto &colors = style::Status(ui, status);
    const auto a = meldra::ui::flow::ItemMin(), b = meldra::ui::flow::ItemMax();
    auto draw = ui.Runtime().Painter();
    draw->AddRectFilled(a, b, style::Color(colors.surface), s.Px(theme.metrics.tagRadius));
    if (theme.metrics.borderWidth > 0)
        draw->AddRect(a, b, style::Color(colors.border), s.Px(theme.metrics.tagRadius),
                      s.Px(theme.metrics.borderWidth));
    widgets::Caption(ui, label, {a.x + s.Px(theme.metrics.tagPaddingX), a.y},
                     {b.x - s.Px(theme.metrics.tagPaddingX), b.y}, tone);
}
} // namespace violet_ui
