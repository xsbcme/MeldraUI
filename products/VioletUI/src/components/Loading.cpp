#include "detail/DisabledScope.h"
#include "detail/IdScope.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include "widgets/detail/SpinnerDrawing.h"
#include <algorithm>
#include <cmath>
#include <meldra/containers/ScrollArea.h>
#include <meldra/detail/Ui.h>
#include <stdexcept>
#include <violet_ui/components/Loading.h>
#include <violet_ui/widgets/Text.h>
namespace violet_ui
{
void Loading(Context &ui, const char *id, meldra::geometry::Size size, bool active,
             const std::function<void()> &content, const LoadingOptions &options)
{
    if (!content || !std::isfinite(size.width) || !std::isfinite(size.height) || size.width <= 0 ||
        size.height <= 0 || size.width > 100000 || size.height > 100000)
        throw std::invalid_argument("Loading needs content and positive LU bounds");
    const auto spinnerSize = MeasureSpinner(ui, options.spinner).preferred;
    detail::IdScope identity(ui, id);
    meldra::containers::ScrollArea area(detail::UiAccess::Containers(ui), "region", size, ui.Scale(),
                                          {false, false});
    if (!area.Snapshot().contentVisible)
        return;
    {
        detail::DisabledScope disabled(active && options.blocking);
        content();
    }
    if (!active)
        return;
    const auto &t = style::Get(ui);
    const auto &s = ui.Scale();
    const auto origin = area.Snapshot().geometry.localToScreen.origin;
    const auto extent = area.Snapshot().geometry.size;
    const meldra::Vec2 min{origin.x, origin.y},
        max{origin.x + s.Px(extent.width), origin.y + s.Px(extent.height)};
    const float padding = s.Px(t.metrics.feedbackPadding),
                gap = options.text.empty() ? 0 : s.Px(t.metrics.feedbackGap);
    const float textWidth = std::max(0.f, extent.width - t.metrics.feedbackPadding * 2);
    const auto textSize =
        options.text.empty()
            ? ControlSize{}
            : MeasureText(
                  ui, options.text,
                  {.layout = TextLayout::Wrap, .width = textWidth, .widthMode = TextWidthMode::Fixed});
    const float spinner = s.Px(spinnerSize.width), textHeight = s.Px(textSize.preferred.height);
    const float paintedTextWidth =
        options.text.empty()
            ? 0
            : meldra::ui::flow::MeasureText(options.text.data(), options.text.data() + options.text.size(),
                                              false, s.Px(textWidth))
                  .x;
    const float top = min.y + std::max(0.f, (max.y - min.y - spinner - gap - textHeight) / 2);
    area.PaintOverlay([&](meldra::graphics::Canvas &draw) {
        draw.AddRectFilled(min, max, style::Color(t.colors.loadingBackdrop), s.Px(t.metrics.feedbackRadius));
        widgets::DrawSpinner(ui, draw, {(min.x + max.x) / 2, top + spinner / 2}, spinner, options.spinner);
        if (!options.text.empty() && textWidth > 0)
            draw.AddText(
                {}, meldra::ui::flow::FontSize(),
                {std::max(min.x + padding, (min.x + max.x - paintedTextWidth) / 2), top + spinner + gap},
                style::Color(t.colors.text), options.text.data(), options.text.data() + options.text.size(),
                s.Px(textWidth));
    });
}
} // namespace violet_ui
