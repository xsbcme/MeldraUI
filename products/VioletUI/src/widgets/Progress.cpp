#include "detail/Caption.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/widgets/Progress.h>
namespace violet_ui
{
void Progress(Context &ui, const char *id, float fraction, float width, const ProgressOptions &options)
{
    const auto &theme = style::Get(ui);
    if (!std::isfinite(fraction) || !std::isfinite(width) || width < 0)
        throw std::invalid_argument("Progress requires a finite fraction and nonnegative width");
    detail::IdScope identity(ui, id);
    const auto &s = ui.Scale();
    if (width == 0)
        width = std::max(0.f, s.Lu(meldra::ui::flow::Available().x));
    const float height = std::max({theme.metrics.control, theme.metrics.progressTrack,
                                   s.Lu(meldra::ui::flow::FontSize()) + 2 * theme.metrics.choicePaddingY});
    meldra::ui::flow::Reserve(s.Px(width, height));
    if (!meldra::ui::interaction::Visible())
        return;
    fraction = std::clamp(fraction, 0.f, 1.f);
    auto color = theme.colors.accent;
    switch (options.status)
    {
    case ProgressStatus::Success:
        color = theme.colors.success;
        break;
    case ProgressStatus::Warning:
        color = theme.colors.warning;
        break;
    case ProgressStatus::Error:
        color = theme.colors.error;
        break;
    default:
        break;
    }
    const auto min = meldra::ui::flow::ItemMin(), max = meldra::ui::flow::ItemMax();
    char number[16];
    std::snprintf(number, sizeof(number), "%.0f%%", fraction * 100);
    const float valueWidth =
        options.showValue && width >= theme.metrics.progressValueBreakpoint
            ? meldra::ui::flow::MeasureText("100%").x + s.Px(theme.metrics.progressValuePadding)
            : 0;
    const float right = std::max(min.x, max.x - valueWidth), centerY = (min.y + max.y) / 2;
    const float track = s.Px(theme.metrics.progressTrack);
    auto draw = meldra::ui::paint::Current();
    draw->AddRectFilled({min.x, centerY - track / 2}, {right, centerY + track / 2},
                        style::Color(theme.colors.element), track / 2);
    if (fraction > 0)
        draw->AddRectFilled({min.x, centerY - track / 2},
                            {min.x + (right - min.x) * fraction, centerY + track / 2}, style::Color(color),
                            track / 2);
    if (valueWidth > 0)
        widgets::Caption(number, {right + s.Px(theme.metrics.progressValueGap), min.y}, max,
                         theme.colors.text);
}
} // namespace violet_ui
