#pragma once
#include "style/Style.h"
#include <algorithm>
#include <meldra/detail/Ui.h>
#include <violet_ui/widgets/ColorSwatch.h>

namespace violet_ui::widgets
{
// Each checker cell is composited before inherited alpha is applied, for both slider orientations.
inline void PaintOpacityRamp(Context &ui, const ColorRgba &value, meldra::Vec2 a, meldra::Vec2 b,
                             bool horizontal)
{
    const auto &t = style::Get(ui);
    auto draw = meldra::ui::paint::Current();
    const float cell = ui.Scale().Px(t.metrics.colorChecker);
    const auto rgb = meldra::Pack({value.r, value.g, value.b, 1});
    for (int row = 0; a.y + row * cell < b.y; ++row)
        for (int column = 0; a.x + column * cell < b.x; ++column)
        {
            const float x0 = a.x + column * cell, x1 = std::min(b.x, x0 + cell);
            const float y0 = a.y + row * cell, y1 = std::min(b.y, y0 + cell);
            const auto bg = (row + column) % 2 ? t.colors.colorCheckerDark : t.colors.colorCheckerLight;
            const auto first = style::Color(
                style::Mix(bg, rgb, horizontal ? (x0 - a.x) / (b.x - a.x) : 1 - (y0 - a.y) / (b.y - a.y)));
            const auto last = style::Color(
                style::Mix(bg, rgb, horizontal ? (x1 - a.x) / (b.x - a.x) : 1 - (y1 - a.y) / (b.y - a.y)));
            draw.AddRectGradient({x0, y0}, {x1, y1}, first, horizontal ? last : first, last,
                                 horizontal ? first : last);
        }
}
// Shared product painting, no layout submission: safe inside a larger field's native hit target.
inline void PaintColorSwatch(Context &ui, const ColorRgba &value, meldra::Vec2 a, meldra::Vec2 b,
                             ColorSwatchMode mode)
{
    const auto &theme = style::Get(ui);
    auto draw = meldra::ui::paint::Current();
    const float cell = ui.Scale().Px(theme.metrics.colorChecker);
    const float split = mode == ColorSwatchMode::Opaque  ? b.x
                        : mode == ColorSwatchMode::Alpha ? a.x
                                                         : (a.x + b.x) / 2;
    const auto rgb = meldra::Pack({value.r, value.g, value.b, 1});
    if (split > a.x)
        draw->AddRectFilled(a, {split, b.y}, style::Color(rgb));
    // Composite first, then apply inherited disabled alpha exactly once.
    for (int row = 0; a.y + row * cell < b.y; ++row)
        for (int column = 0; split + column * cell < b.x; ++column)
        {
            const auto bg =
                (row + column) % 2 ? theme.colors.colorCheckerDark : theme.colors.colorCheckerLight;
            draw->AddRectFilled(
                {split + column * cell, a.y + row * cell},
                {std::min(b.x, split + (column + 1) * cell), std::min(b.y, a.y + (row + 1) * cell)},
                style::Color(style::Mix(bg, rgb, value.a)));
        }
    if (theme.metrics.borderWidth > 0)
        draw->AddRect(a, b, style::Color(theme.colors.border), 0, ui.Scale().Px(theme.metrics.borderWidth));
}
} // namespace violet_ui::widgets
