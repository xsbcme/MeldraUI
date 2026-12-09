#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/widgets/Tooltip.h>
namespace violet_ui
{
namespace
{
class TooltipStyleScope
{
  public:
    explicit TooltipStyleScope(Context &ui)
    {
        const auto &theme = style::Get(ui);
        meldra::ui::appearance::Push(
            meldra::ui::Metric::WindowPadding,
            ui.Scale().Px(theme.metrics.tooltipPaddingX, theme.metrics.tooltipPaddingY));
        meldra::ui::appearance::Push(meldra::ui::Metric::PopupRounding,
                                       ui.Scale().Px(theme.metrics.tooltipRadius));
        meldra::ui::appearance::Push(meldra::ui::Metric::PopupBorderSize,
                                       ui.Scale().Px(theme.metrics.borderWidth));
        meldra::ui::appearance::PushColor(meldra::ui::ColorRole::PopupBg,
                                            meldra::ui::Unpack(theme.colors.tooltipSurface));
        meldra::ui::appearance::PushColor(meldra::ui::ColorRole::Border,
                                            meldra::ui::Unpack(theme.colors.border));
    }
    ~TooltipStyleScope()
    {
        meldra::ui::appearance::PopColor(2);
        meldra::ui::appearance::Pop(3);
    }
    TooltipStyleScope(const TooltipStyleScope &) = delete;
    TooltipStyleScope &operator=(const TooltipStyleScope &) = delete;
};
} // namespace
bool Tooltip(Context &ui, const char *id, std::string_view content, const TooltipOptions &options)
{
    const auto &theme = style::Get(ui);
    if (!std::isfinite(options.maxWidth) || options.maxWidth <= 0)
        throw std::invalid_argument("Tooltip maximum width must be finite and positive");
    detail::IdScope identity(ui, id);
    if (options.disabled || content.empty())
        return false;
    const auto flags = options.instant
                           ? meldra::ui::interaction::Instant | meldra::ui::interaction::AllowDisabled
                           : meldra::ui::interaction::Tooltip;
    if (!meldra::ui::interaction::Hovered(flags))
        return false;
    TooltipStyleScope style(ui);
    if (!meldra::ui::overlay::BeginHint())
        return false;
    const float viewportWidth = meldra::ui::flow::CurrentViewport().WorkSize.x;
    meldra::ui::flow::PushWrap(
        std::max(1.f, std::min(ui.Scale().Px(options.maxWidth),
                               viewportWidth - ui.Scale().Px(theme.metrics.tooltipBoundary))));
    meldra::ui::flow::Text(content.data(), content.data() + content.size());
    meldra::ui::flow::PopWrap();
    meldra::ui::overlay::EndHint();
    return true;
}
} // namespace violet_ui
