#include "detail/IconDrawing.h"
#include "detail/SpinnerDrawing.h"
#include "state/ContextState.h"
#include "style/Style.h"
#include <cmath>
#include <meldra/detail/Ui.h>
#include <stdexcept>
namespace violet_ui
{
ControlSize MeasureSpinner(Context &ui, const SpinnerOptions &o)
{
    if (!std::isfinite(o.size) || o.size < 0 || o.size > 100000 || !std::isfinite(o.speed) || o.speed < 0 ||
        o.speed > 20)
        throw std::invalid_argument("Invalid spinner size/speed");
    widgets::ToneColor(ui, o.tone);
    const float size = o.size == 0 ? style::Get(ui).metrics.spinnerSize : o.size;
    return {{size, size}, {size, size}};
}
void Spinner(Context &ui, const SpinnerOptions &options)
{
    const float size = ui.Scale().Px(MeasureSpinner(ui, options).preferred.width);
    const auto p = meldra::ui::flow::Cursor();
    meldra::ui::flow::Reserve({size, size});
    if (!meldra::ui::interaction::Visible())
        return;
    auto canvas = ui.Runtime().Painter();
    widgets::DrawSpinner(ui, canvas, {p.x + size / 2, p.y + size / 2}, size, options);
}
} // namespace violet_ui
namespace violet_ui::widgets
{
void DrawSpinner(Context &ui, meldra::graphics::Canvas &draw, meldra::Vec2 center, float sizePx,
                 const SpinnerOptions &options)
{
    const float stroke = ui.Scale().Px(style::Get(ui).metrics.spinnerStroke);
    if (stroke <= 0 || sizePx <= stroke)
        return;
    const float angle =
        static_cast<float>(std::fmod(meldra::ui::session::Time() * options.speed, 1.)) * 6.2831853f;
    draw.PathArcTo(center, (sizePx - stroke) / 2, angle, angle + 4.712389f, 32);
    draw.PathStroke(style::Color(ToneColor(ui, options.tone)), 0, stroke);
}
} // namespace violet_ui::widgets
