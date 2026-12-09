#include "MenuFooter.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <violet_ui/widgets/Text.h>
namespace violet_ui::detail
{
namespace
{
TextOptions FooterText(Context &ui, float widthLU)
{
    return {.tone = TextTone::Muted,
            .layout = TextLayout::Wrap,
            .width = std::max(0.f, widthLU - 2 * style::Get(ui).metrics.horizontalPadding),
            .widthMode = TextWidthMode::Fixed,
            .size = TextSize::Small,
            .align = TextAlign::Center};
}
} // namespace
float MeasureMenuFooter(Context &ui, std::string_view text, float widthLU)
{
    return text.empty() ? 0
                        : MeasureText(ui, text, FooterText(ui, widthLU)).preferred.height +
                              2 * style::Get(ui).metrics.horizontalPadding;
}
void DrawMenuFooter(Context &ui, std::string_view text, float widthLU, float heightLU)
{
    if (text.empty() || widthLU <= 0 || heightLU <= 0)
        return;
    // A fixed child isolates both clipping and flow from the independently scrolling navigation.
    meldra::containers::ChildContainer footer(UiAccess::Containers(ui), "footer", {widthLU, heightLU},
                                                {false, false, false, false});
    const auto &theme = style::Get(ui);
    const float inset = std::min(theme.metrics.horizontalPadding, widthLU / 2);
    const auto p = meldra::ui::flow::SurfaceOrigin();
    if (theme.metrics.borderWidth > 0)
        meldra::ui::paint::Current()->AddLine(
            {p.x + ui.Scale().Px(inset), p.y}, {p.x + ui.Scale().Px(widthLU - inset), p.y},
            style::Color(theme.colors.border), ui.Scale().Px(theme.metrics.borderWidth));
    meldra::ui::flow::LocalCursor(ui.Scale().Px(inset, theme.metrics.horizontalPadding));
    Text(ui, text, FooterText(ui, widthLU));
}
} // namespace violet_ui::detail
